#include <iostream>
#include <thread>
#include <mutex>
#include <chrono>
#include <cmath>
#include <string>

#include <grpcpp/grpcpp.h>
#include "pong.grpc.pb.h"

using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::ServerReaderWriter;
using grpc::Status;

struct WorldState {
    float ball_x = 400.0f; float ball_y = 300.0f;
    float ball_vel_x = 4.0f; float ball_vel_y = 4.0f;
    float left_paddle_y = 250.0f; float right_paddle_y = 250.0f;
    int score_left = 0; int score_right = 0;
};

std::mutex world_mutex;
WorldState world;

void RunPhysics() {
    while (true) {
        {
            std::lock_guard<std::mutex> lock(world_mutex);
            
            
            world.ball_x += world.ball_vel_x;
            world.ball_y += world.ball_vel_y;

            
            if (world.ball_y <= 0 || world.ball_y >= 600) world.ball_vel_y *= -1;

            
          
            if (world.ball_x <= 30 && world.ball_y >= world.left_paddle_y && world.ball_y <= world.left_paddle_y + 100)
                world.ball_vel_x = abs(world.ball_vel_x);
          
            if (world.ball_x >= 770 && world.ball_y >= world.right_paddle_y && world.ball_y <= world.right_paddle_y + 100)
                world.ball_vel_x = -abs(world.ball_vel_x);

          
            if (world.ball_x < 0) {
                world.score_right++; world.ball_x = 400; world.ball_y = 300;
            }
            if (world.ball_x > 800) {
                world.score_left++; world.ball_x = 400; world.ball_y = 300;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(16)); 
    }
}


class PongServiceImpl final : public PongGame::Service {
    Status Conectar(ServerContext* context, ServerReaderWriter<GameState, PlayerInput>* stream) override {
        PlayerInput input;
        while (stream->Read(&input)) { 
            GameState response;
            {
                std::lock_guard<std::mutex> lock(world_mutex);
                
            
                float speed = 10.0f;
                if (input.player_id() == "player1") {
                    if (input.movimento() == PlayerInput::CIMA) world.left_paddle_y -= speed;
                    if (input.movimento() == PlayerInput::BAIXO) world.left_paddle_y += speed;
                } else if (input.player_id() == "player2") {
                    if (input.movimento() == PlayerInput::CIMA) world.right_paddle_y -= speed;
                    if (input.movimento() == PlayerInput::BAIXO) world.right_paddle_y += speed;
                }

            
                response.set_ball_x(world.ball_x);
                response.set_ball_y(world.ball_y);
                response.set_left_paddle_y(world.left_paddle_y);
                response.set_right_paddle_y(world.right_paddle_y);
                response.set_score_left(world.score_left);
                response.set_score_right(world.score_right);
            }
            stream->Write(response);
        }
        return Status::OK;
    }
};

int main() {
    std::thread physics_thread(RunPhysics);
    physics_thread.detach();

    std::string server_address("0.0.0.0:50051");
    PongServiceImpl service;
    ServerBuilder builder;
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);
    std::unique_ptr<Server> server(builder.BuildAndStart());
    std::cout << "🚀 Servidor Pong C++ rodando na porta 50051" << std::endl;
    server->Wait();
    return 0;
}
