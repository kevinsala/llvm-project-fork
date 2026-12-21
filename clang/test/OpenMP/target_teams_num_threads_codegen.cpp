// RUN: %clang_cc1 -verify -fopenmp -triple x86_64-unknown-linux-gnu -fopenmp-targets=spirv64-intel -emit-llvm %s -o - | FileCheck %s --check-prefix=HOST
// RUN: %clang_cc1 -verify -fopenmp -DSEPARATE -triple x86_64-unknown-linux-gnu -fopenmp-targets=spirv64-intel -emit-llvm %s -o - | FileCheck %s --check-prefix=HOST
// RUN: %clang_cc1 -verify -fopenmp -triple x86_64-unknown-linux-gnu -fopenmp-targets=spirv64-intel -emit-llvm-bc %s -o %t-host.bc
// RUN: %clang_cc1 -verify -fopenmp -triple spirv64-intel -fopenmp-is-target-device -fopenmp-host-ir-file-path %t-host.bc -emit-llvm %s -o - | FileCheck %s --check-prefix=DEVICE
// RUN: %clang_cc1 -verify -fopenmp -DSEPARATE -triple x86_64-unknown-linux-gnu -fopenmp-targets=spirv64-intel -emit-llvm-bc %s -o %t-separate-host.bc
// RUN: %clang_cc1 -verify -fopenmp -DSEPARATE -triple spirv64-intel -fopenmp-is-target-device -fopenmp-host-ir-file-path %t-separate-host.bc -emit-llvm %s -o - | FileCheck %s --check-prefix=DEVICE
// expected-no-diagnostics

// Both spellings must produce the same host launch arguments and device bounds.
// Check the thread array in the kernel arguments as well as the scalar argument.
// SPIR-V does not widen the device bound for generic mode's additional warp.
extern "C" {

// DEVICE-DAG: @__omp_offloading_{{.*}}_constant_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 30, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @constant(
// HOST: store [3 x i32] [i32 2, i32 0, i32 0],
// HOST: store [3 x i32] [i32 30, i32 0, i32 0],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 30,
void constant() {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(40)
#else
#pragma omp target teams num_teams(2) thread_limit(40)
#endif
#pragma omp parallel num_threads(30)
  {}
}

// DEVICE-DAG: @__omp_offloading_{{.*}}_clamped_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 8, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @clamped(
// HOST: store [3 x i32] [i32 8, i32 0, i32 0],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 8,
void clamped() {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(8)
#else
#pragma omp target teams num_teams(2) thread_limit(8)
#endif
#pragma omp parallel num_threads(64)
  {}
}

// DEVICE-DAG: @__omp_offloading_{{.*}}_dynamic_threads_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 40, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @dynamic_threads(
// HOST: [[NT_CMP:%.*]] = icmp ult i32 40, [[NT:%.*]]
// HOST: [[NT_MIN:%.*]] = select i1 [[NT_CMP]], i32 40, i32 [[NT]]
// HOST: [[NT_ARRAY:%.*]] = insertvalue [3 x i32] zeroinitializer, i32 [[NT_MIN]], 0
// HOST: store [3 x i32] [[NT_ARRAY]],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 [[NT_MIN]],
void dynamic_threads(int n) {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(40)
#else
#pragma omp target teams num_teams(2) thread_limit(40)
#endif
#pragma omp parallel num_threads(n)
  {}
}

// DEVICE-DAG: @__omp_offloading_{{.*}}_dynamic_limit_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 30, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @dynamic_limit(
// HOST: [[TL_CMP:%.*]] = icmp ult i32 [[TL:%.*]], 30
// HOST: [[TL_MIN:%.*]] = select i1 [[TL_CMP]], i32 [[TL]], i32 30
// HOST: [[TL_ARRAY:%.*]] = insertvalue [3 x i32] zeroinitializer, i32 [[TL_MIN]], 0
// HOST: store [3 x i32] [[TL_ARRAY]],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 [[TL_MIN]],
void dynamic_limit(int limit) {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(limit)
#else
#pragma omp target teams num_teams(2) thread_limit(limit)
#endif
#pragma omp parallel num_threads(30)
  {}
}

// DEVICE-DAG: @__omp_offloading_{{.*}}_dynamic_both_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 0, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @dynamic_both(
// HOST: [[BOTH_CMP:%.*]] = icmp ult i32 [[BOTH_TL:%.*]], [[BOTH_NT:%.*]]
// HOST: [[BOTH_MIN:%.*]] = select i1 [[BOTH_CMP]], i32 [[BOTH_TL]], i32 [[BOTH_NT]]
// HOST: [[BOTH_ARRAY:%.*]] = insertvalue [3 x i32] zeroinitializer, i32 [[BOTH_MIN]], 0
// HOST: store [3 x i32] [[BOTH_ARRAY]],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 [[BOTH_MIN]],
void dynamic_both(int limit, int n) {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(limit)
#else
#pragma omp target teams num_teams(2) thread_limit(limit)
#endif
#pragma omp parallel num_threads(n)
  {}
}

// DEVICE-DAG: @__omp_offloading_{{.*}}_serialized_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 30, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @serialized(
// HOST: store [3 x i32] [i32 1, i32 0, i32 0],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 1,
void serialized() {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(40)
#else
#pragma omp target teams num_teams(2) thread_limit(40)
#endif
#pragma omp parallel num_threads(30) if(parallel : 0)
  {}
}

// A standalone parallel's nonconstant if clause has no captured pre-init, so
// the existing combined-case analysis retains the num_threads launch request.
// DEVICE-DAG: @__omp_offloading_{{.*}}_conditional_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 30, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @conditional(
// HOST: store [3 x i32] [i32 30, i32 0, i32 0],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 30,
void conditional(int cond) {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(40)
#else
#pragma omp target teams num_teams(2) thread_limit(40)
#endif
#pragma omp parallel num_threads(30) if(parallel : cond)
  {}
}

// The shared analysis does not look through the distribute loop body, so both
// spellings retain the teams limit for a separately nested parallel region.
// DEVICE-DAG: @__omp_offloading_{{.*}}_distribute_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 40, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @distribute(
// HOST: store [3 x i32] [i32 40, i32 0, i32 0],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 40,
void distribute() {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(40)
#else
#pragma omp target teams num_teams(2) thread_limit(40)
#endif
#pragma omp distribute
  for (int i = 0; i < 100; ++i) {
#pragma omp parallel num_threads(19)
    {}
  }
}

// DEVICE-DAG: @__omp_offloading_{{.*}}_distribute_parallel_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 19, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @distribute_parallel(
// HOST: store [3 x i32] [i32 19, i32 0, i32 0],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 19,
void distribute_parallel() {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(40)
#else
#pragma omp target teams num_teams(2) thread_limit(40)
#endif
#pragma omp distribute parallel for num_threads(19)
  for (int i = 0; i < 100; ++i) {
  }
}

// A nested parallel must not replace the outer parallel's launch request.
// DEVICE-DAG: @__omp_offloading_{{.*}}_nested_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 30, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @nested(
// HOST: store [3 x i32] [i32 30, i32 0, i32 0],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 30,
void nested() {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(40)
#else
#pragma omp target teams num_teams(2) thread_limit(40)
#endif
#pragma omp parallel num_threads(30)
  {
#pragma omp parallel num_threads(5)
    {}
  }
}

// Multiple parallel regions must retain the teams limit.
// DEVICE-DAG: @__omp_offloading_{{.*}}_multiple_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 40, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @multiple(
// HOST: store [3 x i32] [i32 40, i32 0, i32 0],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 40,
void multiple() {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(40)
#else
#pragma omp target teams num_teams(2) thread_limit(40)
#endif
  {
#pragma omp parallel num_threads(30)
    {}
#pragma omp parallel num_threads(40)
    {}
  }
}

// DEVICE-DAG: @__omp_offloading_{{.*}}_no_parallel_l{{[0-9]+}}_kernel_environment = {{.*}}i32 1, i32 40, i32 2, i32 2, i32 0 }
// HOST-LABEL: define {{.*}}void @no_parallel(
// HOST: store [3 x i32] [i32 40, i32 0, i32 0],
// HOST: call i32 @__tgt_target_kernel({{.*}}i32 2, i32 40,
void no_parallel() {
#ifdef SEPARATE
#pragma omp target
#pragma omp teams num_teams(2) thread_limit(40)
#else
#pragma omp target teams num_teams(2) thread_limit(40)
#endif
  {}
}

} // extern "C"
