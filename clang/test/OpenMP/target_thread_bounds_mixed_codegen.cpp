// RUN: %clang_cc1 -fopenmp -fopenmp-version=61 -x c++ -triple x86_64-unknown-unknown -fopenmp-targets=spirv64 -emit-llvm-bc %s -o %t-host.bc
// RUN: %clang_cc1 -fopenmp -fopenmp-version=61 -x c++ -triple spirv64 -fopenmp-targets=spirv64 -fopenmp-is-target-device -fopenmp-host-ir-file-path %t-host.bc -emit-llvm %s -o - | FileCheck %s

// A dynamic value in one dimension does not erase a constant bound in another.
void mixed_thread_limit(int dynamic_limit) {
#pragma omp target teams thread_limit(dims(2): 32, dynamic_limit)
  {}
}

// The thread_limit has more dimensions than the bound collected from the
// nested num_threads clause. The dynamic value used to make truncate grow the
// bounds vector.
void wider_dynamic_thread_limit(int dynamic_limit) {
#pragma omp target thread_limit(dims(2): dynamic_limit, 8)
#pragma omp parallel num_threads(4)
  {}
}

// SPIR-V does not add a warp to the compile-time thread bound.
// CHECK: "omp_target_thread_limit"="32"
