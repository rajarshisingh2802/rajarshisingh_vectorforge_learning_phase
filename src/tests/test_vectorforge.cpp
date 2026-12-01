#include<iostream>
#include<bits/stdc++.h>
#include<filesystem>

#include "similaritymetric.hpp"
#include "vectorengine.hpp"

namespace fs = std::filesystem;

using namespace std;

static int g_passed = 0;
static int g_failed = 0;

bool EqualApprox(double a,double b,double eps = 1e-4f) {
    return fabs(a - b) < eps;
}

void expect(bool condition, const string& msg) {
    if(!condition) {
        throw runtime_error("Assertion failed: " + msg);
    }
}

template <typename Fn>
void expectThrows(Fn&& fn,const string& msg) {
    bool threw = false;
    try {
        fn();
    } catch(const exception&) {
        threw = true;
    }
    expect(threw, msg + " (expected an exception)");
}

void runTest(const string& name, const function<void()>& fn) {
    try {
        fn();
        cout << "[PASS]" << name << "\n";
        ++g_passed;
    } catch(const exception& e) {
        cerr << "[FAIL]" << name << " -> "<< e.what() << "\n";
        ++g_failed;
    }
}


void TestSimilarityMetric() {
    auto l2 = CreateDistanceMetric::StringToMetric("l2");
    auto cosine = CreateDistanceMetric::StringToMetric("cosine");
    auto dot = CreateDistanceMetric::StringToMetric("dot");

    expect(EqualApprox(l2->compute({1.0f,2.0f,3.0f},{4.0f,6.0f,3.0f}),5.0f),
    "L2 distance should be 5.0");

    // Cosine: 1 - (3*4 + 4*3) / (5 * 5) = 1 - 24/25 = 0.04
    expect(EqualApprox(cosine->compute({3.0f, 4.0f}, {4.0f, 3.0f}), 0.04f),
           "Cosine distance for (3,4) and (4,3) should equal 0.04");
    // Orthogonal vectors -> cosine distance = 1.0
    expect(EqualApprox(cosine->compute({1.0f, 0.0f}, {0.0f, 1.0f}), 1.0f),
           "Orthogonal cosine distance should equal 1.0");
    // Identical direction -> cosine distance = 0.0
    expect(EqualApprox(cosine->compute({1.0f, 2.0f}, {2.0f, 4.0f}), 0.0f),
           "Collinear cosine distance should equal 0.0");

    // Dot product (negated so smaller = closer): -(1*4 + 2*(-5) + 3*6) = -12.0
    expect(EqualApprox(dot->compute({1.0f, 2.0f, 3.0f}, {4.0f, -5.0f, 6.0f}), -12.0f),
           "Negated dot product should equal -12.0");

    //invalid inputs
    expectThrows([&]() { cosine->compute({0.0f, 0.0f}, {1.0f, 0.0f}); },
                 "Cosine zero vector");
    expectThrows([&]() { l2->compute({1.0f, 2.0f}, {1.0f, 2.0f, 3.0f}); },
                 "Metric dimension mismatch");
}

void testTopKSearch() {

    const string logPath = "test_topk.log";
    fs::remove(logPath);

    {

    VectorEngine engine(3,CreateDistanceMetric::StringToMetric("l2"),logPath);

    //inserting 25 vectors
   //adding the vectors in scrambled order since gcd(7,25) = 1
   //therfore we would get the complete set of residues when multiplied by 0 to 24
   for(int i = 0;i < 25;i++) {
        int id = (i*7)%25 + 1;
        engine.insert(to_string(id),{static_cast<float>(id),0.0f,0.0f});
   }

   vector<double> query = {0.0f,0.0f,0.0f};

   auto top3 = engine.search(query, 3);
   expect(top3.size() == 3,"Top 3 should return 3 results");
   for(int i = 0;i < 3;i++) {
        expect(top3[i].id == to_string(i + 1), "Top-3 order mismatch at index " + std::to_string(i));
        expect(EqualApprox(top3[i].distance, static_cast<float>(i + 1)), "Top-3 distance mismatch");
   }

    auto top5 = engine.search(query, 5);
    expect(top5.size() == 5, "Top-5 should return 5 results");
    for (int i = 0; i < 5; ++i) {
        expect(top5[i].id == to_string(i + 1), "Top-5 order mismatch at index " + std::to_string(i));
    }

}

    fs::remove(logPath);
}

void TestUpdateAndDelete() {
    const string logPath = "test_update_delete.log";
    fs::remove(logPath);

    {

    VectorEngine engine(2, CreateDistanceMetric::StringToMetric("l2"),logPath);
    engine.insert("1",{1.0f,0.0f});
    engine.insert("2",{5.0f,0.0f});

    //initially id 1 is closest to origin
    auto res1 = engine.search({0.0f,0.0f},2);
    expect(res1[0].id == to_string(1),"Id 1 should initially be closest");
    
    //updating id 1
    engine.insert("1",{20.0f,0.0f});
    auto res2 = engine.search({0.0f,0.0f},2);
    expect(res2[0].id == to_string(2),"After update Id 2 should be closest");
    expect(res2[1].id == to_string(1) && EqualApprox(res2[1].distance, 20.0f),
           "Updated vector ID 1 should reflect new distance 20.0");

    //delete id 2 and verify that it disappears
    engine.remove("2");
    auto res3 = engine.search({0.0f,0.0f},5);
    expect(res3.size() == 1 && res3[0].id == to_string(1), "Deleted ID 2 must not appear in search results");

    }

    fs::remove(logPath);
}

void TestEdgeCases() {
    const string logPath = "test_edge.log";
    fs::remove(logPath);

    {

    VectorEngine engine(3,CreateDistanceMetric::StringToMetric("l2"),logPath);

    //edgecase 1 search on empty engine
    expect(engine.search({1.0f, 2.0f, 3.0f}, 3).empty(), "Empty engine search should return empty");

    // 2. Delete non-existent ID
    engine.remove("999");

    // 3. Empty vector & mismatched dimensions
    expectThrows([&]() { engine.insert("1", {}); }, "Empty vector insert");
    expectThrows([&]() { engine.insert("1", {1.0f, 2.0f}); }, "Wrong dimension insert");

    // 4. k = 0
    expect(engine.search({0.0f, 0.0f, 0.0f}, 0).empty(), "k=0 should return empty");

    // 5. k larger than stored vector count
    engine.insert("1",{1.0f,0.0f,0.0f});
    engine.insert("2",{5.0f,0.0f,0.0f});
    auto all = engine.search({0.0f, 0.0f, 0.0f}, 50);
    expect(all.size() == 2 && all[0].id == to_string(1) && all[1].id == to_string(2),
           "k > N should return all N vectors sorted");

    // 6. Query dimension mismatch
    expectThrows([&]() { engine.search({1.0f, 2.0f}, 2); }, "Wrong dimension query");

    }

    fs::remove(logPath);
}

void TestCrashRecovery() {
    const string logPath = "test_recovery.log";
    fs::remove(logPath);

    vector<double> query = {1.5f, 0.0f, 0.0f};
    vector<Searchres> beforeCrash;

    // Scope 1: insert 5, delete 2, capture results, then destroy engine (RAII closes WAL)
    {
        VectorEngine engine(3, CreateDistanceMetric::StringToMetric("l2"), logPath);
        engine.insert("1", {1.0f, 0.0f, 0.0f});
        engine.insert("2", {2.0f, 0.0f, 0.0f});
        engine.insert("3", {3.0f, 0.0f, 0.0f});
        engine.insert("4", {4.0f, 0.0f, 0.0f});
        engine.insert("5", {5.0f, 0.0f, 0.0f});

        engine.remove("2");
        engine.remove("4");

        beforeCrash = engine.search(query, 5);
        expect(beforeCrash.size() == 3, "Should have 3 vectors before crash");
    } // engine destroyed here

    // Scope 2: create a brand-new engine on the same log, recover, and compare
    {
        VectorEngine recoveredEngine(3, CreateDistanceMetric::StringToMetric("l2"), logPath);
        recoveredEngine.recover();

        auto afterCrash = recoveredEngine.search(query, 5);
        expect(afterCrash.size() == beforeCrash.size(), "Recovered result count mismatch");

        for (size_t i = 0; i < beforeCrash.size(); i++) {
            expect(afterCrash[i].id == beforeCrash[i].id, "Recovered ID mismatch");
            expect(EqualApprox(afterCrash[i].distance, beforeCrash[i].distance),
                "Recovered distance mismatch");
        }
    }

    fs::remove(logPath);
}

int main() {
runTest(" Distance Formulas", TestSimilarityMetric);
    runTest(" Top-K Search (25 vectors)", testTopKSearch);
    runTest(" Update and Delete", TestUpdateAndDelete);
    runTest(" Edge Cases", TestEdgeCases);
    runTest(" Crash Recovery", TestCrashRecovery);

    std::cout << "\nResults: " << g_passed << " passed, " << g_failed << " failed.\n";
    return g_failed == 0 ? 0 : 1;
}
