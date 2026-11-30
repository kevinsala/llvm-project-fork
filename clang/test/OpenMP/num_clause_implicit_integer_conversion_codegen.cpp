// RUN: %clang_cc1 -fopenmp -fopenmp-version=61 -std=c++11 -triple powerpc64le-unknown-unknown -fopenmp-targets=powerpc64le-ibm-linux-gnu -emit-llvm %s -o - | FileCheck %s

struct Count {
  operator int() const;
};

void test_converted_list_entries(Count count) {
#pragma omp target teams num_teams(dims(2): 2, count) thread_limit(dims(2): 4, count)
  {}
}

// CHECK: call{{.*}}@_ZNK5CountcviEv
// CHECK: call{{.*}}@_ZNK5CountcviEv
