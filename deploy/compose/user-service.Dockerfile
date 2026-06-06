FROM golang:1.24-alpine AS builder

WORKDIR /build

COPY services/user-service/ .
RUN go mod download && \
    CGO_ENABLED=0 go build -o /build/bin/huayan-user-service ./cmd/server

FROM alpine:3.21

RUN apk add --no-cache ca-certificates tzdata

COPY --from=builder /build/bin/huayan-user-service /app/huayan-user-service

EXPOSE 8082

ENTRYPOINT ["/app/huayan-user-service"]
