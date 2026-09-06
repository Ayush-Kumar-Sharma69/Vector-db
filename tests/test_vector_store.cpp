#include <iostream>
#include <cassert>
#include <vector>
#include "vector_store.h" // Includes the loader you just built
#include "vector_record.h"

void test_siftsmall_loader() {
    std::cout << "Starting Section 2 Validation Test..." << std::endl;

    // Load the base dataset
    std::string file_path = "../data/siftsmall_base.fvecs";
    std::vector<VectorRecord<float>> dataset;
    
    try {
        dataset = VectorStoreIO::read_vecs<float>(file_path);
    } catch (const std::exception& e) {
        std::cerr << "Test Failed: Exception thrown - " << e.what() << std::endl;
        return;
    }

    // 1. Assert exactly 10,000 vectors are loaded
    assert(dataset.size() == 10000 && "Dataset size must be exactly 10,000");
    std::cout << "✓ Dataset size validated: " << dataset.size() << " vectors." << std::endl;

    // 2. Assert the dimension of every vector is exactly 128
    for (const auto& record : dataset) {
        assert(record.dimension() == 128 && "Vector dimension must be exactly 128");
    }
    std::cout << "✓ Vector dimensions validated: All 128 dimensions." << std::endl;
    
    std::cout << "Section 2 Validation Test Passed!" << std::endl;
}

int main() {
    test_siftsmall_loader();
    return 0;
}