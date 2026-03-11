# ── Stage 1: Compile WASM ──────────────────────────────────────────────────
FROM emscripten/emsdk:3.1.58 AS wasm-builder

WORKDIR /app

# Install Eigen3 headers
RUN apt-get update && apt-get install -y --no-install-recommends libeigen3-dev \
    && rm -rf /var/lib/apt/lists/*

COPY cpp/          ./cpp/
COPY build_wasm.sh .

RUN chmod +x build_wasm.sh \
    && EIGEN_DIR=/usr/include/eigen3 ./build_wasm.sh

# ── Stage 2: Build SvelteKit app ───────────────────────────────────────────
FROM node:20-alpine AS node-builder

WORKDIR /app

COPY package*.json ./
RUN npm ci

# Inject compiled WASM artifacts
COPY --from=wasm-builder /app/static/wasm ./static/wasm

COPY . .
RUN npm run build

# ── Stage 3: Production runner ─────────────────────────────────────────────
FROM node:20-alpine AS runner

WORKDIR /app

COPY --from=node-builder /app/build         ./build
COPY --from=node-builder /app/node_modules  ./node_modules
COPY package.json .

# Persistent SQLite data directory
RUN mkdir -p data

EXPOSE 3000
ENV NODE_ENV=production
ENV PORT=3000

CMD ["node", "build"]
