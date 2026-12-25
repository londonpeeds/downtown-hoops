#include <SDL.h>
#include <SDL_ttf.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

struct Vec2 {
  float x = 0.0f;
  float y = 0.0f;
};

struct Actor {
  Vec2 pos;
  Vec2 vel;
  float radius = 24.0f;
  float facing = 1.0f;
  SDL_Color color;
};

constexpr int kVirtualWidth = 960;
constexpr int kVirtualHeight = 600;

SDL_Color rgb(int r, int g, int b, int a = 255) {
  return SDL_Color{static_cast<Uint8>(r), static_cast<Uint8>(g),
                   static_cast<Uint8>(b), static_cast<Uint8>(a)};
}

float clamp(float value, float low, float high) {
  return std::max(low, std::min(value, high));
}

float distance(Vec2 a, Vec2 b) {
  return std::hypot(a.x - b.x, a.y - b.y);
}

void drawCircle(SDL_Renderer* renderer, Vec2 center, float radius,
                SDL_Color color) {
  SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
  for (int y = -static_cast<int>(radius); y <= static_cast<int>(radius); ++y) {
    int width = static_cast<int>(std::sqrt(radius * radius - y * y));
    SDL_RenderDrawLine(renderer, static_cast<int>(center.x - width),
                       static_cast<int>(center.y + y),
                       static_cast<int>(center.x + width),
                       static_cast<int>(center.y + y));
  }
}

void drawRect(SDL_Renderer* renderer, SDL_Rect rect, SDL_Color color) {
  SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
  SDL_RenderFillRect(renderer, &rect);
}

void drawOutlineRect(SDL_Renderer* renderer, SDL_Rect rect,
                     SDL_Color color, int thickness = 3) {
  SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
  for (int i = 0; i < thickness; ++i) {
    SDL_Rect edge = {rect.x + i, rect.y + i, rect.w - i * 2,
                     rect.h - i * 2};
    SDL_RenderDrawRect(renderer, &edge);
  }
}

void drawText(SDL_Renderer* renderer, TTF_Font* font, const std::string& text,
              int x, int y, SDL_Color color, bool centered = false,
              float scale = 1.0f) {
  if (!font || text.empty()) return;
  SDL_Surface* surface =
      TTF_RenderText_Blended(font, text.c_str(), color);
  if (!surface) return;
  SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
  if (!texture) {
    SDL_FreeSurface(surface);
    return;
  }
  SDL_Rect rect{x, y, static_cast<int>(surface->w * scale),
                static_cast<int>(surface->h * scale)};
  if (centered) rect.x -= rect.w / 2;
  SDL_RenderCopy(renderer, texture, nullptr, &rect);
  SDL_FreeSurface(surface);
  SDL_DestroyTexture(texture);
}

struct Button {
  SDL_Rect rect;
  bool down = false;
};

bool pointInRect(int x, int y, const SDL_Rect& rect) {
  return x >= rect.x && x <= rect.x + rect.w &&
         y >= rect.y && y <= rect.y + rect.h;
}

struct Game {
  enum class State { Menu, Playing, Paused, Ended };
  State state = State::Menu;

  Actor player{{360.0f, 420.0f}, {}, 24.0f, 1.0f, rgb(22, 134, 217)};
  Actor enemy{{650.0f, 350.0f}, {}, 24.0f, -1.0f, rgb(223, 63, 63)};
  Vec2 hoop{858.0f, 172.0f};
  Actor ball{{0.0f, 0.0f}, {}, 12.0f, 1.0f, rgb(243, 107, 33)};
  bool ballHeld = true;
  bool ballInAir = false;
  bool shotCharging = false;
  float shotCharge = 0.0f;
  float possessionLock = 0.0f;

  int playerScore = 0;
  int enemyScore = 0;
  float timeLeft = 60.0f;
  float messageTimer = 0.0f;
  std::string status = "DRIBBLE READY";

  SDL_Rect up{120, 470, 54, 54};
  SDL_Rect left{60, 530, 54, 54};
  SDL_Rect down{120, 530, 54, 54};
  SDL_Rect right{180, 530, 54, 54};
  SDL_Rect shoot{810, 480, 100, 100};
  SDL_Rect pauseButton{20, 18, 42, 42};

  bool leftHeld = false;
  bool rightHeld = false;
  bool upHeld = false;
  bool downHeld = false;
  bool shootHeld = false;

  void resetBall(bool forPlayer) {
    ballHeld = true;
    ballInAir = false;
    shotCharging = false;
    shotCharge = 0.0f;
    possessionLock = 0.35f;
    ball.pos = {player.pos.x + player.facing * 18.0f, player.pos.y - 32.0f};
    ball.vel = {};
  }

  void resetPositions() {
    player.pos = {360.0f, 420.0f};
    player.vel = {};
    enemy.pos = {650.0f, 350.0f};
    enemy.vel = {};
    resetBall(true);
  }

  void start() {
    playerScore = 0;
    enemyScore = 0;
    timeLeft = 60.0f;
    status = "DRIBBLE READY";
    resetPositions();
    state = State::Playing;
  }

  void enemyShoot() {
    ballInAir = true;
    ballHeld = false;
    Vec2 delta = {hoop.x - enemy.pos.x, hoop.y - enemy.pos.y};
    float length = std::hypot(delta.x, delta.y);
    ball.pos = {enemy.pos.x, enemy.pos.y - 34.0f};
    ball.vel = {delta.x / length * 330.0f,
                delta.y / length * 330.0f - 230.0f};
    status = "DEFEND!";
    messageTimer = 0.8f;
  }

  void releaseShot() {
    if (!shotCharging) return;
    shotCharging = false;
    float power = clamp(shotCharge, 0.35f, 1.0f);
    ballInAir = true;
    ballHeld = false;
    ball.pos = {player.pos.x, player.pos.y - 34.0f};
    Vec2 delta = {hoop.x - player.pos.x, hoop.y - player.pos.y};
    float length = std::hypot(delta.x, delta.y);
    ball.vel = {delta.x / length * (280.0f + power * 170.0f),
                delta.y / length * (280.0f + power * 170.0f) - 290.0f * power};
    status = "IN THE AIR";
    shotCharge = 0.0f;
  }

  void update(float dt) {
    if (state != State::Playing) return;

    timeLeft -= dt;
    if (timeLeft <= 0.0f) {
      timeLeft = 0.0f;
      state = State::Ended;
    }

    float dx = (rightHeld ? 1.0f : 0.0f) - (leftHeld ? 1.0f : 0.0f);
    float dy = (downHeld ? 1.0f : 0.0f) - (upHeld ? 1.0f : 0.0f);
    if (dx != 0.0f || dy != 0.0f) {
      float length = std::hypot(dx, dy);
      dx /= length; dy /= length;
      player.facing = dx >= 0.0f ? 1.0f : -1.0f;
    }
    player.vel = {dx * 220.0f, dy * 220.0f};
    player.pos.x = clamp(player.pos.x + player.vel.x * dt, 36.0f, hoop.x - 22.0f);
    player.pos.y = clamp(player.pos.y + player.vel.y * dt, 95.0f, kVirtualHeight - 42.0f);

    Vec2 target = ballInAir ? Vec2{hoop.x - 90.0f, hoop.y + 155.0f}
                            : Vec2{player.pos.x - 75.0f, player.pos.y};
    Vec2 delta = {target.x - enemy.pos.x, target.y - enemy.pos.y};
    float enemyDistance = std::hypot(delta.x, delta.y);
    if (enemyDistance > 20.0f) {
      delta.x /= enemyDistance; delta.y /= enemyDistance;
    } else {
      delta.x = 0.0f; delta.y = 0.0f;
    }
    float enemySpeed = ballInAir ? 125.0f : 150.0f;
    enemy.pos.x = clamp(enemy.pos.x + delta.x * enemySpeed * dt, 36.0f, hoop.x - 28.0f);
    enemy.pos.y = clamp(enemy.pos.y + delta.y * enemySpeed * dt, 95.0f, kVirtualHeight - 42.0f);
    enemy.facing = player.pos.x > enemy.pos.x ? 1.0f : -1.0f;

    possessionLock = std::max(0.0f, possessionLock - dt);
    if (shootHeld && ballHeld && possessionLock <= 0.0f) {
      shotCharging = true;
      status = "HOLD YOUR SHOT";
    }
    if (shotCharging) {
      shotCharge = std::min(1.0f, shotCharge + dt * 0.75f);
    }

    if (possessionLock <= 0.0f && ballHeld && !ballInAir &&
        (std::rand() % 1000) / 1000.0f < dt * 0.24f) {
      enemyShoot();
    }

    if (ballHeld) {
      ball.pos = {player.pos.x + player.facing * 18.0f, player.pos.y - 32.0f};
    }
    if (ballInAir) {
      ball.vel.y += 620.0f * dt;
      ball.pos.x += ball.vel.x * dt;
      ball.pos.y += ball.vel.y * dt;

      if (ball.pos.y > kVirtualHeight - 26.0f) {
        ball.pos.y = kVirtualHeight - 26.0f;
        ball.vel.y *= -0.5f;
        ball.vel.x *= 0.78f;
        if (std::abs(ball.vel.y) < 55.0f) resetBall(true);
      }
      if (ball.pos.x < ball.radius) {
        ball.pos.x = ball.radius; ball.vel.x *= -0.72f;
      }
      if (ball.pos.x > kVirtualWidth - ball.radius) {
        ball.pos.x = kVirtualWidth - ball.radius; ball.vel.x *= -0.72f;
      }

      if (ball.vel.y > 0.0f &&
          ball.pos.y > hoop.y - 8.0f &&
          ball.pos.y < hoop.y + 12.0f &&
          ball.pos.x > hoop.x - 46.0f &&
          ball.pos.x < hoop.x + 46.0f) {
        playerScore += 2;
        status = "BUCKET! +2";
        messageTimer = 1.2f;
        resetBall(true);
      } else if (ball.pos.y > hoop.y + 55.0f) {
        resetBall(true);
      }
    }

    if (messageTimer > 0.0f) {
      messageTimer -= dt;
      if (messageTimer <= 0.0f) status = "DRIBBLE READY";
    }
  }

  void drawCourt(SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 204, 151, 98, 255);
    SDL_RenderClear(renderer);

    drawRect(renderer, {0, 70, kVirtualWidth, 530}, rgb(194, 139, 84));
    drawOutlineRect(renderer, {30, 100, kVirtualWidth - 60, kVirtualHeight - 150},
                    rgb(238, 218, 180), 5);
    drawOutlineRect(renderer, {210, 100, 300, 450}, rgb(238, 218, 180), 5);
    drawOutlineRect(renderer, {690, 100, 240, 450}, rgb(238, 218, 180), 5);

    SDL_SetRenderDrawColor(renderer, 238, 218, 180, 255);
    SDL_Rect line{480, 100, 5, 450};
    SDL_RenderFillRect(renderer, &line);
    drawCircle(renderer, {482, 325}, 70, rgb(194, 139, 84));
    SDL_SetRenderDrawColor(renderer, 238, 218, 180, 255);
    for (int r = 66; r <= 68; ++r) {
      for (int a = 0; a < 360; ++a) {
        float angle = a * 3.14159265f / 180.0f;
        SDL_RenderDrawPoint(renderer, static_cast<int>(482 + std::cos(angle) * r),
                            static_cast<int>(325 + std::sin(angle) * r));
      }
    }

    drawRect(renderer, {890, 145, 24, 220}, rgb(238, 218, 180));
    drawOutlineRect(renderer, {824, 134, 70, 62}, rgb(238, 218, 180), 7);
    drawOutlineRect(renderer, {846, 194, 28, 95}, rgb(237, 101, 35), 5);
  }

  void drawActor(SDL_Renderer* renderer, const Actor& actor, bool hasHead) {
    drawCircle(renderer, {actor.pos.x, actor.pos.y}, actor.radius, actor.color);
    drawCircle(renderer, {actor.pos.x, actor.pos.y - 5.0f}, 9.0f,
               rgb(52, 49, 43));
    drawRect(renderer, {static_cast<int>(actor.pos.x - 18),
                        static_cast<int>(actor.pos.y + 18), 36, 18},
             actor.color);
  }

  void draw(SDL_Renderer* renderer, TTF_Font* font, TTF_Font* smallFont) {
    drawCourt(renderer);

    SDL_Color ink = rgb(16, 23, 34);
    SDL_Color cream = rgb(243, 234, 212);
    drawRect(renderer, {0, 0, kVirtualWidth, 70}, ink);
    drawText(renderer, smallFont, "DOWNTOWN HOOPS", 74, 22, rgb(255, 255, 255));

    drawCircle(renderer, {41, 35}, 24, rgb(243, 107, 33));
    drawText(renderer, smallFont, "DH", 29, 25, rgb(255, 255, 255), false, 0.9f);

    drawRect(renderer, {350, 12, 260, 46}, cream);
    drawText(renderer, font, std::to_string(playerScore), 405, 9, rgb(22, 134, 217));
    drawText(renderer, smallFont, " : ", 472, 21, ink);
    drawText(renderer, font, std::to_string(enemyScore), 495, 9, rgb(223, 63, 63));
    drawText(renderer, smallFont, std::to_string(static_cast<int>(timeLeft)),
             562, 22, ink);

    drawActor(renderer, player, true);
    drawActor(renderer, enemy, true);
    drawCircle(renderer, ball.pos, ball.radius, ball.color);

    drawRect(renderer, {0, kVirtualHeight - 55, kVirtualWidth, 55}, rgb(236, 226, 200));
    drawOutlineRect(renderer, {118, 516, 118, 76}, ink, 4);
    drawRect(renderer, up, leftHeld ? rgb(199, 220, 60) : rgb(255, 255, 255));
    drawRect(renderer, left, leftHeld ? rgb(199, 220, 60) : rgb(255, 255, 255));
    drawRect(renderer, down, downHeld ? rgb(199, 220, 60) : rgb(255, 255, 255));
    drawRect(renderer, right, rightHeld ? rgb(199, 220, 60) : rgb(255, 255, 255));
    drawOutlineRect(renderer, up, ink);
    drawOutlineRect(renderer, left, ink);
    drawOutlineRect(renderer, down, ink);
    drawOutlineRect(renderer, right, ink);
    drawText(renderer, smallFont, "A", left.x + 20, left.y + 18, ink);
    drawText(renderer, smallFont, "W", up.x + 20, up.y + 18, ink);
    drawText(renderer, smallFont, "S", down.x + 20, down.y + 18, ink);
    drawText(renderer, smallFont, "D", right.x + 20, right.y + 18, ink);

    drawCircle(renderer, {static_cast<float>(shoot.x + 50),
                          static_cast<float>(shoot.y + 50)},
               50, rgb(243, 107, 33));
    drawOutlineRect(renderer, shoot, ink, 5);
    drawText(renderer, smallFont, "SHOOT", shoot.x + 22, shoot.y + 39, rgb(255, 255, 255));

    drawRect(renderer, {380, 535, 340, 16}, rgb(255, 255, 255));
    drawOutlineRect(renderer, {380, 535, 340, 16}, ink, 3);
    drawRect(renderer, {383, 538, static_cast<int>(334 * shotCharge), 10},
             rgb(199, 220, 60));
    drawText(renderer, smallFont, status, 550, 560, ink, true);

    drawRect(renderer, pauseButton, rgb(22, 28, 38));
    drawOutlineRect(renderer, pauseButton, rgb(255, 255, 255), 3);
    drawText(renderer, smallFont, "II", 32, 30, rgb(255, 255, 255));

    if (state == State::Menu) {
      SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
      SDL_SetRenderDrawColor(renderer, 16, 23, 34, 180);
      SDL_Rect shade{0, 0, kVirtualWidth, kVirtualHeight};
      SDL_RenderFillRect(renderer, &shade);
      drawRect(renderer, {275, 180, 410, 240}, cream);
      drawOutlineRect(renderer, {275, 180, 410, 240}, ink, 6);
      drawText(renderer, font, "OWN THE COURT", 480, 220, ink, true);
      drawText(renderer, smallFont, "60 SECOND STREET MATCH", 480, 280, rgb(243, 107, 33), true);
      drawRect(renderer, {390, 320, 180, 60}, rgb(243, 107, 33));
      drawOutlineRect(renderer, {390, 320, 180, 60}, ink, 4);
      drawText(renderer, smallFont, "START GAME", 480, 340, rgb(255, 255, 255), true);
    } else if (state == State::Paused) {
      SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
      SDL_SetRenderDrawColor(renderer, 16, 23, 34, 180);
      SDL_Rect shade{0, 0, kVirtualWidth, kVirtualHeight};
      SDL_RenderFillRect(renderer, &shade);
      drawRect(renderer, {300, 210, 360, 180}, cream);
      drawOutlineRect(renderer, {300, 210, 360, 180}, ink, 6);
      drawText(renderer, font, "PAUSED", 480, 235, ink, true);
      drawRect(renderer, {390, 300, 180, 60}, rgb(243, 107, 33));
      drawOutlineRect(renderer, {390, 300, 180, 60}, ink, 4);
      drawText(renderer, smallFont, "RESUME", 480, 320, rgb(255, 255, 255), true);
    } else if (state == State::Ended) {
      SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
      SDL_SetRenderDrawColor(renderer, 16, 23, 34, 180);
      SDL_Rect shade{0, 0, kVirtualWidth, kVirtualHeight};
      SDL_RenderFillRect(renderer, &shade);
      drawRect(renderer, {275, 180, 410, 240}, cream);
      drawOutlineRect(renderer, {275, 180, 410, 240}, ink, 6);
      std::string result = playerScore == enemyScore ? "DRAW" :
                           playerScore > enemyScore ? "YOU WIN" : "YOU LOSE";
      drawText(renderer, font, result, 480, 220, ink, true);
      drawText(renderer, smallFont,
               std::to_string(playerScore) + " - " + std::to_string(enemyScore),
               480, 280, rgb(243, 107, 33), true);
      drawRect(renderer, {390, 320, 180, 60}, rgb(243, 107, 33));
      drawOutlineRect(renderer, {390, 320, 180, 60}, ink, 4);
      drawText(renderer, smallFont, "PLAY AGAIN", 480, 340, rgb(255, 255, 255), true);
    }
  }
};

int main(int argc, char** argv) {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) return 1;
  if (TTF_Init() != 0) {
    SDL_Quit();
    return 1;
  }

  SDL_Window* window = SDL_CreateWindow(
      "Downtown Hoops", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
      960, 600, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
  if (!window) {
    TTF_Quit();
    SDL_Quit();
    return 1;
  }

  SDL_Renderer* renderer =
      SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!renderer) {
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    return 1;
  }
  SDL_RenderSetLogicalSize(renderer, kVirtualWidth, kVirtualHeight);
  SDL_RenderSetIntegerScale(renderer, SDL_TRUE);

  TTF_Font* font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 34);
  TTF_Font* smallFont = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 18);

  Game game;
  bool running = true;
  Uint64 previous = SDL_GetPerformanceCounter();

  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) running = false;

      if (event.type == SDL_KEYDOWN) {
        switch (event.key.keysym.sym) {
          case SDLK_a: case SDLK_LEFT: game.leftHeld = true; break;
          case SDLK_d: case SDLK_RIGHT: game.rightHeld = true; break;
          case SDLK_w: case SDLK_UP: game.upHeld = true; break;
          case SDLK_s: case SDLK_DOWN: game.downHeld = true; break;
          case SDLK_SPACE: game.shootHeld = true; break;
          case SDLK_ESCAPE:
            if (game.state == Game::State::Playing) game.state = Game::State::Paused;
            else if (game.state == Game::State::Paused) game.state = Game::State::Playing;
            break;
        }
      } else if (event.type == SDL_KEYUP) {
        switch (event.key.keysym.sym) {
          case SDLK_a: case SDLK_LEFT: game.leftHeld = false; break;
          case SDLK_d: case SDLK_RIGHT: game.rightHeld = false; break;
          case SDLK_w: case SDLK_UP: game.upHeld = false; break;
          case SDLK_s: case SDLK_DOWN: game.downHeld = false; break;
          case SDLK_SPACE:
            game.shootHeld = false;
            game.releaseShot();
            break;
        }
      }

      if (event.type == SDL_MOUSEBUTTONDOWN || event.type == SDL_FINGERDOWN) {
        int x, y;
        if (event.type == SDL_MOUSEBUTTONDOWN) {
          x = event.button.x; y = event.button.y;
          SDL_Rect viewport;
          SDL_RenderGetLogicalSize(renderer, &viewport.w, &viewport.h);
          SDL_GetWindowSize(window, &viewport.w, &viewport.h);
          x = x * kVirtualWidth / viewport.w;
          y = y * kVirtualHeight / viewport.h;
        } else {
          x = static_cast<int>(event.tfinger.x * kVirtualWidth);
          y = static_cast<int>(event.tfinger.y * kVirtualHeight);
        }

        if (game.state == Game::State::Menu &&
            pointInRect(x, y, {390, 320, 180, 60})) game.start();
        else if (game.state == Game::State::Paused &&
                 pointInRect(x, y, {390, 300, 180, 60})) game.state = Game::State::Playing;
        else if (game.state == Game::State::Ended &&
                 pointInRect(x, y, {390, 320, 180, 60})) game.start();
        else if (pointInRect(x, y, game.pauseButton)) {
          if (game.state == Game::State::Playing) game.state = Game::State::Paused;
          else if (game.state == Game::State::Paused) game.state = Game::State::Playing;
        } else if (game.state == Game::State::Playing) {
          if (pointInRect(x, y, game.left)) game.leftHeld = true;
          if (pointInRect(x, y, game.right)) game.rightHeld = true;
          if (pointInRect(x, y, game.up)) game.upHeld = true;
          if (pointInRect(x, y, game.down)) game.downHeld = true;
          if (pointInRect(x, y, game.shoot)) game.shootHeld = true;
        }
      }

      if (event.type == SDL_MOUSEBUTTONUP || event.type == SDL_FINGERUP) {
        if (event.type == SDL_MOUSEBUTTONUP) {
          game.leftHeld = false;
          game.rightHeld = false;
          game.upHeld = false;
          game.downHeld = false;
        }
        game.shootHeld = false;
        game.releaseShot();
      }

      if (event.type == SDL_WINDOWEVENT &&
          event.window.event == SDL_WINDOWEVENT_RESIZED) {
        SDL_RenderSetIntegerScale(renderer, SDL_TRUE);
      }
    }

    Uint64 current = SDL_GetPerformanceCounter();
    float dt = static_cast<float>(current - previous) /
               static_cast<float>(SDL_GetPerformanceFrequency());
    previous = current;
    dt = std::min(dt, 0.05f);
    game.update(dt);
    game.draw(renderer, font, smallFont);
    SDL_RenderPresent(renderer);
  }

  if (font) TTF_CloseFont(font);
  if (smallFont) TTF_CloseFont(smallFont);
  TTF_Quit();
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
