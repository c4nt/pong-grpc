#!/bin/bash

echo "🚀 Iniciando Build do Projeto Pong gRPC..."

# 1. Instalar dependências Python
echo "🐍 Instalando dependências Python..."
pip install -r requirements.txt

# 2. Gerar códigos do Proto (Python)
echo "📄 Gerando stubs Python..."
python -m grpc_tools.protoc -I./proto --python_out=./client --grpc_python_out=./client ./proto/pong.proto

# 3. Gerar códigos do Proto (C++)
echo "➕ Gerando stubs C++..."
protoc -I./proto --cpp_out=./server ./proto/pong.proto
protoc -I./proto --grpc_out=./server --plugin=protoc-gen-grpc=`which grpc_cpp_plugin` ./proto/pong.proto

# 4. Compilar o Servidor
echo "🔨 Compilando servidor C++..."
cd server
g++ -std=c++17 server.cc pong.pb.cc pong.grpc.pb.cc -o servidor_pong $(pkg-config --libs --cflags protobuf grpc++) -lpthread -lgrpc++_reflection -ldl
cd ..

echo "✅ Build concluído! Agora siga as instruções do README."
