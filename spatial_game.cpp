// Spatial Evolutionary Game Theory - 空间进化博弈论
// 蝴蝶效应：自私个体的局部决策如何导致集体的合作或背叛
// 2026-05-28 ♠️

#include <SFML/Graphics.hpp>
#include <fstream>
#include <random>
#include <vector>
#include <array>

constexpr int W = 800, H = 800;
constexpr int ROWS = 80, COLS = 80;
constexpr float CELL = float(W) / ROWS;
constexpr int N = ROWS * COLS;

// 博弈收益矩阵 (Snow Drift / 鹰鸽博弈)
constexpr float R = 1.0f, S = -0.5f, T = 1.2f, P = 0.0f;
auto payoff(int sa, int sb) -> std::array<float,2> {
    if (sa==1 && sb==1) return {P,P};
    if (sa==0 && sb==0) return {R,R};
    return {(sa==1)?T:S, (sb==1)?T:S};
}

struct Agent { int strategy; float fitness = 0.0f; };

int main(int argc, char** argv) {
    bool headless = (argc > 1 && std::string(argv[1]) == "--headless");
    std::mt19937 rng(20260528);
    std::vector<Agent> pop(N);
    for (auto& a : pop) a.strategy = rng() % 2;

    sf::RenderWindow* win = nullptr;
    sf::Uint8* pixels = new sf::Uint8[W * H * 4];
    if (!headless) {
        win = new sf::RenderWindow(sf::VideoMode(W, H), "Spatial Game - 蝴蝶效应");
        win->setFramerateLimit(30);
    }

    auto render = [&]() {
        for (int i = 0; i < N; i++) {
            int r = i / COLS, c = i % COLS;
            int x0 = c * CELL, y0 = r * CELL;
            sf::Color col = pop[i].strategy ? sf::Color(200, 20, 20) : sf::Color(20, 160, 200);
            for (int py = y0; py < y0 + CELL && py < H; py++)
                for (int px = x0; px < x0 + CELL && px < W; px++) {
                    int idx = (py * W + px) * 4;
                    pixels[idx]=col.r; pixels[idx+1]=col.g; pixels[idx+2]=col.b; pixels[idx+3]=255;
                }
        }
    };

    auto nb8 = [&](int idx) {
        int r = idx / COLS, c = idx % COLS;
        std::vector<int> n;
        for (int dr=-1; dr<=1; dr++) for (int dc=-1; dc<=1; dc++) if (dr||dc)
            n.push_back(((r+dr+ROWS)%ROWS)*COLS+(c+dc+COLS)%COLS);
        return n;
    };

    int gen = 0,coop=0;
    std::ofstream log("spatial_game.log");
    while (true) {
        // 计算适应度
        for (int i=0;i<N;i++) {
            float f=0.0f;
            for(int nb:nb8(i)) {
                auto [pa,pb]=payoff(pop[i].strategy, pop[nb].strategy);
                f+=pa;
            }
            pop[i].fitness=f;
        }
        // 进化：模仿最优邻居+突变
        std::vector<Agent> nxt=pop;
        for(int i=0;i<N;i++) {
            int best=i; float bf=pop[i].fitness;
            for(int nb:nb8(i)) if(pop[nb].fitness>bf){best=nb;bf=pop[nb].fitness;}
            if(rng()/float(rng.max())<0.001f) nxt[i].strategy=1-nxt[i].strategy;
            else nxt[i].strategy=pop[best].strategy;
        }
        pop.swap(nxt); gen++;
        coop=0; for(auto& a:pop) coop+=(a.strategy==0);
        float ratio=coop*100.0f/N;
        log<<"Gen "<<gen<<": Co-op "<<int(ratio)<<"% ("<<coop<<"/"<<N<<")\n";
        log.flush();
        if(gen%50==0) printf("Gen %d: Co-op %.1f%%\n", gen, ratio);
        if(win) {
            sf::Event ev; while(win->pollEvent(ev)) if(ev.type==sf::Event::Closed){delete win;return 0;}
            render(); sf::Texture t; t.create(W,H); t.update(pixels);
            sf::Sprite s(t);
            sf::Text txt; sf::Font f; f.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf");
            txt.setFont(f); txt.setString("Gen:"+std::to_string(gen)+" Co-op:"+std::to_string(int(ratio))+"%");
            txt.setPosition(10,10); txt.setCharacterSize(22); txt.setFillColor(sf::Color::White);
            win->clear(); win->draw(s); win->draw(txt); win->display();
        } else if(gen>=500) break;
    }
    delete[] pixels;
    if(win) delete win;
    return 0;
}
