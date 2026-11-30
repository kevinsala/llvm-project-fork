// RUN: %clang_cc1 -fopenmp -fopenmp-version=61 -x c++ -triple x86_64-unknown-linux-gnu -fopenmp-targets=x86_64-unknown-linux-gnu -emit-llvm %s -o /dev/null

// CodeGen ignores the empty statement when finding the parallel directive.
// The inexpensive Sema check only compares clauses on the same directive,
// so the mismatched dimensions must still be safe to handle in CodeGen.
void extra_statement(int x, int y) {
#pragma omp target thread_limit(dims(1): x)
  {
    ;
#pragma omp parallel num_threads(dims(2): x, y)
    {}
  }
}
