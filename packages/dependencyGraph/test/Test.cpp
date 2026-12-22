
#include <iostream>
#include <string>
#include <chrono>
#include <memory>

#include "cppns/dependencyGraph/DependencyGraph.h"
#include "cppns/memory/Memory.h"
#include "cppns/container/Map.h"
#include "cppns/container/Vector.h"

#include "cppns/io/core/BinaryArchive.h"
#include "cppns/io/core/StringArchive.h"
#include "cppns/io/core/TextArchive.h"

#include "cppns/io/core/Printer.h"

using namespace std::chrono;

struct SObject {

    SObject(const std::string& inName): mName(inName) {}

    void display() const {
        print << mName << EOL;
    }

    std::string mName;
};

struct SResource {
    size_t mId = 0;

    explicit SResource(const size_t inId): mId(inId) {}

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const SResource& inResource) {
        inArchive << inResource.mId;
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const SResource& inResource) {
        inArchive << inResource.mId;
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const SResource& inResource) {
        inArchive << inResource.mId;
        return inArchive;
    }
};

struct SBuffer : SResource {
    using SResource::SResource;

    SBuffer(const std::string_view inName, const size_t inId): SResource(inId), mName(inName) {}

    std::string mName;
};

struct TestCommandBuffer {

    struct PassInfo {
        std::string mName;
        size_t mNodeId; // ID in the dependency graph
    };

    struct ResourceLifetime {
        TShared<SBuffer> mBuf;
        bool mExternallyOwned = false; // skip automatic destruction
        size_t mFirstPassIndex = SIZE_MAX; // pass where resource is first used
        size_t mLastPassIndex  = 0;        // pass where resource is last used
    };

    void markExternal(const TShared<SBuffer>& inBuffer) {
        if (!mLifetimes.isValid(inBuffer->mId)) {
            mLifetimes.push(inBuffer->mId, ResourceLifetime{inBuffer, true});
            return;
        }
        mLifetimes.get(inBuffer->mId).mExternallyOwned = true;
    }

    void trackResource(const TShared<SBuffer>& inBuffer) {
        if (!mLifetimes.isValid(inBuffer->mId)) {
            mLifetimes.push(inBuffer->mId, ResourceLifetime{inBuffer});
        }
        auto& [buf, ext, firstPassIndex, lastPassIndex] = mLifetimes.get(inBuffer->mId);
        if (mCurrentPassIndex < firstPassIndex) firstPassIndex = mCurrentPassIndex;
        if (mCurrentPassIndex > firstPassIndex) lastPassIndex = mCurrentPassIndex;
    }

    void startNewPass(const std::string& inString) {
        mCurrentPassIndex = mDependencyGraph.addNode(TShared<SObject>(inString));
        mPasses.push({inString, mCurrentPassIndex});
    }

    // Read
    void bindVertexBuffers(const TShared<SBuffer>& inBuffer) {
        trackResource(inBuffer);
        mDependencyGraph.addRead(mCurrentPassIndex, inBuffer.staticCast<SResource>());
    }

    // Read
    void use(const TShared<SBuffer>& inBuffer) {
        trackResource(inBuffer);
        mDependencyGraph.addRead(mCurrentPassIndex, inBuffer.staticCast<SResource>());
    }

    // Write
    void draw(const TShared<SBuffer>& inBuffer) {
        trackResource(inBuffer);
        mDependencyGraph.addWrite(mCurrentPassIndex, inBuffer.staticCast<SResource>());
    }

    // Read from one buffer, write to another
    void copyBuffer(const TShared<SBuffer>& inSrc, const TShared<SBuffer>& inDst) {
        trackResource(inSrc);
        trackResource(inDst);
        mDependencyGraph.addRead(mCurrentPassIndex, inSrc.staticCast<SResource>());
        mDependencyGraph.addWrite(mCurrentPassIndex, inDst.staticCast<SResource>());
    }

    // After recording, infer destruction order from lifetimes
    TVector<TShared<SBuffer>> buildDestructionOrder() {
        // Sort resources by their last used pass, descending
        // Resources last used latest are destroyed first? No —
        // resources last used EARLIEST are destroyed first (they're done sooner)
        TVector<TPair<size_t, ResourceLifetime>> sorted;
        for (auto& lifetime : mLifetimes) {
            if (lifetime.second().mExternallyOwned) continue;
            sorted.push(lifetime);
        }

        sorted.sort([](const auto& fst, const auto& snd) {
            return fst.second().mLastPassIndex < snd.second().mLastPassIndex; // earliest last-use first
        });

        TVector<TShared<SBuffer>> destructionOrder;
        for (auto& pair : sorted)
            destructionOrder.push(pair.second().mBuf);

        return destructionOrder;
    }

    TVector<PassInfo> mPasses;

    TMap<size_t, ResourceLifetime> mLifetimes;

    size_t mCurrentPassIndex = 0;

    mutable TRWDependencyGraph<TShared<SObject>, TShared<SResource>, TKahnTopologicalSort> mDependencyGraph;
};

cppns_main() {

    {
        TestCommandBuffer cmd{};

        cmd.startNewPass("Base Pass");

        // Enforced Unique IDs per node
        TShared<SBuffer> vBuffer{"vBuffer", 0};
        TShared<SBuffer> colorBuffer{"colorBuffer", 1};
        TShared<SBuffer> depthBuffer{"depthBuffer", 2};
        TShared<SBuffer> finalBuffer{"finalBuffer", 3};

        // Binding vertices
        cmd.bindVertexBuffers(vBuffer);

        // Drawing on gBuffer
        cmd.draw(colorBuffer);
        cmd.draw(depthBuffer);

        // Copy to end
        cmd.copyBuffer(colorBuffer, finalBuffer);

        cmd.startNewPass("Reflection Pass");

        TShared<SBuffer> postReflect{"postReflect", 4};

        cmd.use(finalBuffer);
        cmd.use(depthBuffer);
        cmd.draw(postReflect);

        cmd.startNewPass("Post Process");

        TShared<SBuffer> ppBuffer{"ppBuffer", 5};
        cmd.markExternal(ppBuffer);

        cmd.use(postReflect);

        // Post process (a few effects or so)
        cmd.draw(finalBuffer);
        cmd.draw(finalBuffer);
        cmd.draw(finalBuffer);

        cmd.copyBuffer(finalBuffer, ppBuffer);

        const auto order = cmd.buildDestructionOrder();

        for (const auto& resource : order)
            print << "Destroy resource " << resource->mName << " after pass "
                      << cmd.mPasses[cmd.mLifetimes.get(resource->mId).mLastPassIndex].mName << "\n";

        // We should be able to infer what resource we can destroy first, and what can be done in parallel (have multiple threads destruct or so)
        // A good way to do this is to construct another graph

        return 0;
    }

    {
        TRWDependencyGraph<TShared<SObject>, TShared<SResource>, TKahnTopologicalSort> graph;

        const TShared<SResource> hdrColor{0};
        const TShared<SResource> depth{1};
        const TShared<SResource> history{2};

        // GBuffer writes HDR + depth
        size_t gbufferPass = graph.addNode(TShared<SObject>("gbufferPass"));
        graph.addWrite(gbufferPass, hdrColor);
        graph.addWrite(gbufferPass, depth);

        // Lighting reads GBuffer HDR + depth, writes HDR (in-place lighting)
        size_t lightingPass = graph.addNode(TShared<SObject>("lightingPass"));
        graph.addRead(lightingPass, hdrColor);
        graph.addRead(lightingPass, depth);
        graph.addWrite(lightingPass, hdrColor);

        // TAA reads current HDR + history, writes HDR
        size_t taaPass = graph.addNode(TShared<SObject>("taaPass"));
        graph.addRead(taaPass, hdrColor);
        graph.addRead(taaPass, history);
        graph.addWrite(taaPass, hdrColor);

        // Bloom threshold reads HDR, writes HDR (destructive)
        size_t bloomThresholdPass = graph.addNode(TShared<SObject>("bloomThresholdPass"));
        graph.addRead(bloomThresholdPass, hdrColor);
        graph.addWrite(bloomThresholdPass, hdrColor);

        // Upscale reads HDR, writes HDR
        size_t upscalePass = graph.addNode(TShared<SObject>("upscalePass"));
        graph.addRead(upscalePass, hdrColor);
        graph.addWrite(upscalePass, hdrColor);

        // Post-process reads HDR, writes HDR
        size_t postProcessPass = graph.addNode(TShared<SObject>("postProcessPass"));
        graph.addRead(postProcessPass, hdrColor);
        graph.addWrite(postProcessPass, hdrColor);

        // History resolve reads final HDR, writes history (feedback loop)
        size_t historyResolvePass = graph.addNode(TShared<SObject>("historyResolvePass"));
        graph.addRead(historyResolvePass, hdrColor);
        graph.addWrite(historyResolvePass, history);

#ifdef USING_CPPNS_CONTAINER
        const auto order = graph.buildExecutionOrder();

        for (const auto& node : order) {
            print << graph.getNode(node)->mName << " -> ";
        }
#else
        const auto order = graph.buildExecutionOrder();

        for (const auto& node : order) {
            print << graph.getNode(node)->name << " -> ";
        }
#endif
        print << EOL << EOL;

        /*
        Resource lifetime tracking,
        aliasing,
        barrier synthesis,
        pass culling,
        track resource usage,
        unused write culling,
        emit barriers,
        and split graphics
         */
    }

    return 0;
}