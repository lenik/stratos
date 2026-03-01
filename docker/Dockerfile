# Stratos Development Environment
FROM leideb:bullseye

# Install build dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    libssl-dev \
    libsqlite3-dev \
    libcurl4-openssl-dev \
    nlohmann-json3-dev \
    libgtest-dev \
    clang-format \
    clang-tidy \
    pkg-config \
    wget \
    curl \
    jq \
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /stratos

# Copy source code
COPY . .

# Create build directory
RUN mkdir -p build

# Build Stratos
WORKDIR /stratos/build
RUN cmake .. -DCMAKE_BUILD_TYPE=Debug
RUN cmake --build . -j$(nproc)

# Create strato user
RUN useradd -m -s /bin/bash strato && \
    mkdir -p /opt/strato && \
    chown -R strato:strato /opt/strato

# Switch to strato user
USER strato
WORKDIR /home/strato

# Default command
CMD ["/bin/bash"]
