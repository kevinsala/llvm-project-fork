// RUN: %clang_cc1 -fopenmp -fopenmp-version=61 -std=c++11 -verify %s

void combined(int x, int y) {
#pragma omp target parallel thread_limit(dims(1): x) num_threads(dims(2): x, y) // expected-error {{number of dimensions in 'num_threads' clause (2) exceeds that in the enclosing 'thread_limit' clause (1)}}
  {}

#pragma omp target teams distribute parallel for thread_limit(dims(1): x) num_threads(dims(2): x, y) // expected-error {{number of dimensions in 'num_threads' clause (2) exceeds that in the enclosing 'thread_limit' clause (1)}}
  for (int i = 0; i < 4; ++i) {}

#pragma omp target parallel thread_limit(dims(2): x, y) num_threads(dims(1): x)
  {}
}

template <int D> void dependent_dims() {
#pragma omp target parallel thread_limit(dims(1): 32) num_threads(dims(D): 4, 2) // expected-error {{number of dimensions in 'num_threads' clause (2) exceeds that in the enclosing 'thread_limit' clause (1)}}
  {}
}
