import grpc
import threading
import time
import sys
import pygame
import pong_pb2
import pong_pb2_grpc

state_lock = threading.Lock()

class GameStateLocal:
    def __init__(self):
        self.ball_x = 400
        self.ball_y = 300
        self.left_y = 250
        self.right_y = 250
        self.score_left = 0
        self.score_right = 0
        self.current_move = pong_pb2.PlayerInput.PARADO
        self.running = True

game_state = GameStateLocal()
PLAYER_ID = "player1"

def generate_requests():
    while game_state.running:
        with state_lock:
            move = game_state.current_move
        yield pong_pb2.PlayerInput(player_id=PLAYER_ID, movimento=move)
        time.sleep(0.03)

def run_network():
    try:
        with grpc.insecure_channel('10.24.21.25:50051') as channel:
            stub = pong_pb2_grpc.PongGameStub(channel)
            responses = stub.Conectar(generate_requests())
            for response in responses:
                if not game_state.running: break
                with state_lock:
                    game_state.ball_x = response.ball_x
                    game_state.ball_y = response.ball_y
                    game_state.left_y = response.left_paddle_y
                    game_state.right_y = response.right_paddle_y
                    game_state.score_left = response.score_left
                    game_state.score_right = response.score_right
    except Exception as e:
        print(f"Erro: {e}")
        game_state.running = False

def run_game():
    pygame.init()
    screen = pygame.display.set_mode((800, 600))
    clock = pygame.time.Clock()
    font = pygame.font.SysFont("Arial", 30)

    threading.Thread(target=run_network, daemon=True).start()

    while game_state.running:
        for event in pygame.event.get():
            if event.type == pygame.QUIT: game_state.running = False
        
        keys = pygame.key.get_pressed()
        new_move = pong_pb2.PlayerInput.PARADO
        if keys[pygame.K_UP]: new_move = pong_pb2.PlayerInput.CIMA
        elif keys[pygame.K_DOWN]: new_move = pong_pb2.PlayerInput.BAIXO
        
        with state_lock: game_state.current_move = new_move
        
        screen.fill((0,0,0))
        with state_lock:
            pygame.draw.circle(screen, (255,255,255), (int(game_state.ball_x), int(game_state.ball_y)), 10)
            pygame.draw.rect(screen, (255,255,255), (20, int(game_state.left_y), 10, 100))
            pygame.draw.rect(screen, (255,255,255), (770, int(game_state.right_y), 10, 100))
            text = font.render(f"{game_state.score_left} x {game_state.score_right}", True, (255,255,255))
            screen.blit(text, (350, 20))
        
        pygame.display.flip()
        clock.tick(60)
    pygame.quit()

if __name__ == "__main__":
    if len(sys.argv) > 1: PLAYER_ID = sys.argv[1]
    run_game()
