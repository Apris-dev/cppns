#pragma once

#include <stdexcept>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <queue>

#ifdef USING_CPPNS_IO_ARCHIVE
#include "cppns/io/archive/HashArchive.h"
#endif

#ifdef USING_CPPNS_CONTAINER
#include "cppns/container/Vector.h"
#endif

template <typename TType, typename TTopologicalSorter>
struct TDependencyGraph {

    virtual ~TDependencyGraph() = default;

    TType& getNode(size_t inId) { return mNodes[inId]; }
    const TType& getNode(size_t inId) const { return mNodes[inId]; }

    template <typename... TArgs>
    size_t addNode(TArgs&&... inArgs) {
        const size_t nodeId = mNodes.size();
        mNodes.emplace_back(std::forward<TArgs>(inArgs)...);
        return nodeId;
    }

#ifdef USING_CPPNS_CONTAINER
    virtual TVector<size_t> buildExecutionOrder() = 0;
#else
    virtual std::vector<size_t> buildExecutionOrder() = 0;
#endif
protected:

    std::vector<TType> mNodes;
    TTopologicalSorter mSorter;
};

// Has simple dependencies
template <typename TType, typename TTopologicalSorter>
struct TSimpleDependencyGraph : TDependencyGraph<TType, TTopologicalSorter> {

    using TDependencyGraph<TType, TTopologicalSorter>::mNodes;
    using TDependencyGraph<TType, TTopologicalSorter>::mSorter;

    void addDependency(const size_t inNode, const size_t inDependency) {
        m_Dependencies[inNode].push_back(inDependency);
    }

#ifdef USING_CPPNS_CONTAINER
    virtual TVector<size_t> buildExecutionOrder() override {
#else
    virtual std::vector<size_t> buildExecutionOrder() override {
#endif
        return mSorter(mNodes, m_Dependencies);
    }

private:

    std::unordered_map<size_t, std::vector<size_t>> m_Dependencies;
};

// Read and Write dependencies
template <typename TType, typename TDependencyType, typename TTopologicalSorter>
struct TRWDependencyGraph : TDependencyGraph<TType, TTopologicalSorter> {

    struct Access {
        size_t mNode;
        enum : uint8 { READ, WRITE } mType;
    };

    using TDependencyGraph<TType, TTopologicalSorter>::mNodes;
    using TDependencyGraph<TType, TTopologicalSorter>::mSorter;

    void addRead(size_t inNode, const TDependencyType& inDependency) {
#ifdef USING_CPPNS_IO_ARCHIVE
        CHashWriter writer;
        writer << inDependency;
        mDependencies[inNode].emplace_back(Access{writer.get(), Access::READ});
#else
        std::hash<TDependencyType> hashValue;
        mDependencies[inNode].emplace_back(Access{hashValue(inDependency), Access::READ});
#endif
    }

    void addWrite(size_t inNode, const TDependencyType& inDependency) {
#ifdef USING_CPPNS_IO_ARCHIVE
        CHashWriter writer;
        writer << inDependency;
        mDependencies[inNode].emplace_back(Access{writer.get(), Access::WRITE});
#else
        std::hash<TDependencyType> hashValue;
        mDependencies[inNode].emplace_back(Access{hashValue(inDependency), Access::WRITE});
#endif
    }

#ifdef USING_CPPNS_CONTAINER
    virtual TVector<size_t> buildExecutionOrder() override {
#else
    virtual std::vector<size_t> buildExecutionOrder() override {
#endif
        std::unordered_map<size_t, std::vector<size_t>> outDependencies;

        struct ResourceState {
            size_t mLastWriter = SIZE_MAX;
           std::unordered_set<size_t> mLastReaders;
        };

        std::unordered_map<size_t, ResourceState> resourceStates;

        for (const auto& [node, accesses] : mDependencies) {
            for (const auto& access : accesses) {
                ResourceState& currentResourceState = resourceStates[access.mNode];

                switch (access.mType) {
                case Access::READ:
                    // RAW - When reading from a resource, the last one who wrote to it must run first
                    if (currentResourceState.mLastWriter != SIZE_MAX && currentResourceState.mLastWriter != node)
                        outDependencies[currentResourceState.mLastWriter].emplace_back(node);
                    currentResourceState.mLastReaders.emplace(node);
                    break;
                case Access::WRITE:
                    // WAW - When writing to a resource, we must wait on the previous writer before writing to it
                    if (currentResourceState.mLastWriter != SIZE_MAX && currentResourceState.mLastWriter != node)
                        outDependencies[currentResourceState.mLastWriter].emplace_back(node);
                    // WAR - When writing to a resource, we must wait on the previous readers before writing to it, as to not change it while reading
                    for (size_t reader : currentResourceState.mLastReaders)
                        if (reader != node)
                            outDependencies[reader].emplace_back(node);
                    currentResourceState.mLastReaders.clear();
                    currentResourceState.mLastWriter = node;
                    break;
                default: break;
                }
            }
        }

        return mSorter(mNodes, outDependencies);
    }

    std::unordered_map<size_t, std::vector<Access>> mDependencies;
};


// Great for simple graphs, but dependents are not always after their base, even if there are no other dependents
// Essentially uses a brute force approach, calculating dependents one by one, despite this, it is quite fast and space efficient
struct TKahnTopologicalSort {

    template <typename TType>
    std::vector<size_t> operator()(const std::vector<TType>& inNodes, const std::unordered_map<size_t, std::vector<size_t>>& inDependencies) const {
        std::vector<int> inDegree;

        // Each node starts with 0 dependencies
        inDegree.reserve(inNodes.size());
        for (size_t i = 0; i < inNodes.size(); ++i)
            inDegree.push_back(0);

        // Add one whenever a node is a dependency, a node that nothing depends on will be 0
        for (size_t i = 0; i < inNodes.size(); ++i)
            if (inDependencies.find(i) != inDependencies.end())
                for (size_t to : inDependencies.at(i))
                    ++inDegree[to];

        // Each node that nothing depends on will be added to queue
        std::queue<size_t> q;
        for (size_t id = 0; id < inDegree.size(); ++id)
            if (inDegree[id] == 0)
                q.push(id);

        std::vector<size_t> order;

        while (!q.empty()) {

            // Push the nodes with no dependencies into the list
            size_t id = q.front(); q.pop();
            order.push_back(id);

            // For each node that is no longer a dependent, add to the queue
            if (inDependencies.find(id) != inDependencies.end()) {
                for (auto& dependency : inDependencies.at(id)) {
                    if (--inDegree[dependency] == 0) {
                        q.push(dependency);
                    }
                }
            }
        }

        if (order.size() != inNodes.size())
            throw std::runtime_error("Cycle detected in dependency graph!");

        return order;
    }
};