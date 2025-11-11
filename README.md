# AetherDB — Distributed LMDB (MVP)

**Phase 1 (MVP):** single-node HTTP server that serves `GET /kv?id=<key>` from an LMDB database and provides health info at `/health`.
Next phases add Raft replication and PQC (post-quantum TLS).

## Build (Ubuntu / WSL2)
```bash
sudo apt update
sudo apt install -y build-essential cmake libboost-all-dev liblmdb-dev curl
mkdir build && cd build
cmake ..
make -j$(nproc)
```

## Run
```bash
# prepare data dir and a sample key/value (foo -> bar)
mkdir -p data
printf "foo\nbar\n" | mdb_load data

# start
./aetherdb 8080
```

## Test
```bash
curl "http://127.0.0.1:8080/health"
curl "http://127.0.0.1:8080/kv?id=foo"
```
