FROM debian:bookworm AS cpp-build
RUN apt-get update && apt-get install -y --no-install-recommends \
    cmake ninja-build g++ git ca-certificates && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CMakeLists.txt .
COPY src ./src
RUN cmake -S . -B /build -G Ninja -DCMAKE_BUILD_TYPE=Release \
 && cmake --build /build --target app

FROM golang:1.23 AS go-build
WORKDIR /svc
COPY s3-queue-service/go.mod s3-queue-service/go.sum ./
RUN go mod download
COPY s3-queue-service/ .
RUN CGO_ENABLED=0 go build -o /out/pv-service ./cmd/pv-service

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
 && rm -rf /var/lib/apt/lists/*
COPY --from=cpp-build /build/app /app/pv_worker
COPY --from=go-build /out/pv-service /app/pv-service
ENV PV_WORKER_BIN=/app/pv_worker
ENTRYPOINT ["/app/pv-service"]