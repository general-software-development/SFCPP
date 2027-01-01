FROM ubuntu:24.04


RUN apt-get update && apt-get install -y \
build-essential \
cmake \
ninja-build \
&& rm -rf /var/lib/apt/lists/*

WORKDIR /workspace

COPY . .

ARG CMAKE_FLAGS=""
RUN cmake -S . -B /build -G Ninja \
    -DENABLE_SANITIZERS=ON \
    -DCMAKE_BUILD_TYPE=Debug \
    ${CMAKE_FLAGS}

RUN cmake --build /build --parallel

ENV ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
ENV UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1

ENTRYPOINT ["/build/sfcpp_tests"]

# docker build -t sfcpp-tests .
# docker run --rm sfcpp-tests
