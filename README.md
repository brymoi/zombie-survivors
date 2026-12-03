# Zombie Survivors

**Português** | [English](#zombie-survivors-english)

Jogo de sobrevivência em primeira pessoa feito em **C** com a biblioteca **[raylib](https://www.raylib.com/)**. Você está preso numa arena murada enquanto zumbis saem do chão e vêm atrás de você: ataque com a espada, controle sua energia e sobreviva o máximo que conseguir.

Projeto Final da disciplina CC2AED2 — UTFPR, Campus Santa Helena (2026).

<p align="center">
  <img src="img/Screenshot_game.png" alt="Gameplay do Zombie Survivors" width="720">
</p>

## Funcionalidades

- Visão em primeira pessoa com câmera controlada pelo mouse.
- Zumbis que nascem do chão em posições aleatórias e perseguem o jogador.
- Ataque com espada animada, que gasta energia.
- Corrida (sprint) com barra de energia que se recupera com o tempo.
- Dificuldade progressiva: o dano aumenta a cada nível e surge um zumbi extra a cada 5 abates (até 10).
- Tela inicial para digitar o nome do jogador.
- **Ranking de recordes salvo em arquivo** (`data/highscores.txt`), com o top 5 exibido na tela de morte.
- Ao digitar o nome, o jogo busca seu recorde anterior ou avisa que nenhum foi encontrado.

<p align="center">
  <img src="img/Screenshot_title.png" alt="Tela inicial do Zombie Survivors" width="560">
</p>

## Controles

| Tecla | Ação |
| --- | --- |
| `W` `A` `S` `D` | Mover |
| Mouse | Olhar ao redor |
| Botão esquerdo do mouse | Atacar (gasta 30 de energia) |
| `Espaço` (segurando, em movimento) | Correr (gasta energia) |
| `Enter` | Confirmar o nome na tela inicial |
| `Espaço` (na tela de morte) | Jogar de novo |
| `Esc` | Sair do jogo |

## Requisitos

- Linux (testado no Debian) ou Windows
- `gcc` e `make` (no Windows, o MinGW-w64: [w64devkit](https://github.com/skeeto/w64devkit) ou [MSYS2](https://www.msys2.org/))
- [raylib](https://github.com/raysan5/raylib) 6.x instalada no sistema (testado com a 6.2).
  - Linux: veja o [guia de instalação no Linux](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux).
  - Windows: use o [instalador oficial da raylib](https://raysan5.itch.io/raylib), que já traz o w64devkit, ou no MSYS2 (terminal UCRT64) instale `mingw-w64-ucrt-x86_64-gcc`, `mingw-w64-ucrt-x86_64-raylib` e `make`. Veja o [guia de instalação no Windows](https://github.com/raysan5/raylib/wiki/Working-on-Windows).

## Como compilar e executar

Na pasta do projeto:

```bash
make
```

```bash
make run
```

```bash
make clean
```

- `make` compila `src/*.c` e gera o executável `build/zombie_survivors` (no Windows, `build/zombie_survivors.exe`).
- `make run` compila, se for preciso, e executa o jogo.
- `make clean` apaga a pasta `build/`.

O Makefile detecta sozinho se está no Linux ou no Windows e escolhe as bibliotecas certas. No Windows ele funciona no terminal do w64devkit, no MSYS2 e também no `cmd`/PowerShell.

- Se o comando `make` não existir no Windows, ele pode se chamar `mingw32-make`.
- Se a raylib estiver numa pasta que o compilador não encontra sozinho (por exemplo, o `.zip` de release baixado do GitHub), informe essa pasta, que deve conter `include/` e `lib/`:

```bash
make RAYLIB_DIR=C:/raylib-6.2_win64_mingw-w64
```

> **Importante:** execute o jogo a partir da raiz do projeto. As pastas `resources/` e `data/` são abertas com caminhos relativos. No Windows, dar dois cliques no `.exe` dentro de `build\` não funciona: use `make run`.

### Pelo VS Code

A pasta `.vscode/` já vem configurada para Linux (é preciso ter a extensão C/C++ da Microsoft). No Windows, os atalhos abaixo só funcionam depois de ajustar os caminhos do `gcc`/`gdb` e do executável (`.exe`) nos arquivos dessa pasta:

- **Ctrl+Shift+B**: compila com o `make`.
- **F5**: compila e executa o jogo dentro do depurador (gdb).
- **Ctrl+Shift+P → Tasks: Run Task**: oferece `make run` e `make clean`.

## Estrutura do projeto

```
projeto_final/
├── Makefile
├── src/
│   ├── main.c        ponto de entrada (só a função main)
│   ├── game.c        lógica, desenho e recursos do jogo
│   └── scores.c      ranking de recordes e leitura/escrita do arquivo
├── include/
│   ├── game.h        constantes, structs e funções públicas do jogo
│   └── scores.h      structs e funções públicas do ranking
├── resources/        texturas e sons
├── data/             highscores.txt (ranking salvo)
├── docs/             orientações do projeto (PDF)
├── img/              capturas de tela
└── build/            arquivos gerados na compilação
```

## Como funciona

O jogo é uma máquina de três estados (`enum GameState`):

```
ENTER_NAME ──Enter──▶ PLAYING ──HP = 0──▶ GAME_OVER
                         ▲                    │
                         └──────Espaço────────┘
```

- **`main.c`** abre a janela e o áudio e roda o laço `UpdateGame` → `DrawGame` até o jogo ser fechado.
- **`game.c`** guarda todo o estado numa única struct `Game`, passada por referência (sem variáveis globais mutáveis). Os inimigos ficam num vetor alocado dinamicamente, que cresce com `realloc` durante a partida.
- **`scores.c`** mantém o ranking num vetor dinâmico ordenado e o lê e grava em `data/highscores.txt`, uma linha por jogador no formato `nome;pontos`.

## Conceitos de C aplicados

| Conceito | Onde aparece |
| --- | --- |
| Entrada e saída | `fgets`, `sscanf`, `printf`, `fprintf`, `snprintf`, leitura do teclado e do mouse |
| Estruturas de controle | `switch` por estado do jogo, `while`, `for`, `if/else` |
| Ponteiros | `Enemy *enemy`, `FILE *file`, `ScoreEntry *entry`, `char *name` |
| Alocação dinâmica | `malloc`, `realloc` e `free` para inimigos e ranking |
| Vetores e matrizes como parâmetro | `DrawWalls(const float walls[][4], …)`, `DrawEnemies(const Enemy enemies[], …)` |
| Vetores, strings e matrizes | matriz `WALL_TRANSFORMS[12][4]`, nome do jogador, mensagens |
| Structs | `Game` aninha `Player`, `GameResources` e `ScoreTable`; passagem por valor e por referência |
| Arquivos | `fopen`, `fgets`, `fprintf` e `fclose` no ranking |
| Modularização | `main.c` + pares `.h`/`.c` para `game` e `scores` |

Todas as falhas de alocação, de abertura de arquivo e de carregamento de recursos mostram uma mensagem de erro.

## Observações

- `resources/music.mp3` é apenas um arquivo provisório. Se ele não for um MP3 válido, o jogo mostra um aviso no terminal e roda sem música.

## Autor

Moisés Bryan Carneiro Roja

---

# Zombie Survivors (English)

[Português](#zombie-survivors) | **English**

A first-person survival game written in **C** with the **[raylib](https://www.raylib.com/)** library. You are trapped in a walled arena while zombies rise from the ground and chase you: swing your sword, manage your energy and survive as long as you can.

Final Project for the CC2AED2 course — UTFPR, Santa Helena Campus (2026).

## Features

- First-person view with mouse-controlled camera.
- Zombies that rise from the ground at random spots and chase the player.
- Animated sword attack that costs energy.
- Sprint with an energy bar that regenerates over time.
- Increasing difficulty: damage grows with each level and an extra zombie appears every 5 kills (up to 10).
- Title screen where the player types their name.
- **High score table saved to a file** (`data/highscores.txt`), with the top 5 shown on the death screen.
- After the name is entered, the game looks up the player's previous best or says no record was found.

## Controls

| Key | Action |
| --- | --- |
| `W` `A` `S` `D` | Move |
| Mouse | Look around |
| Left mouse button | Attack (costs 30 energy) |
| `Space` (held while moving) | Sprint (costs energy) |
| `Enter` | Confirm the name on the title screen |
| `Space` (on the death screen) | Play again |
| `Esc` | Quit |

## Requirements

- Linux (tested on Debian) or Windows
- `gcc` and `make` (on Windows, MinGW-w64: [w64devkit](https://github.com/skeeto/w64devkit) or [MSYS2](https://www.msys2.org/))
- [raylib](https://github.com/raysan5/raylib) 6.x installed on the system (tested with 6.2).
  - Linux: see the [Linux install guide](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux).
  - Windows: use the [official raylib installer](https://raysan5.itch.io/raylib), which ships w64devkit, or in MSYS2 (UCRT64 terminal) install `mingw-w64-ucrt-x86_64-gcc`, `mingw-w64-ucrt-x86_64-raylib` and `make`. See the [Windows install guide](https://github.com/raysan5/raylib/wiki/Working-on-Windows).

## Building and running

From the project folder:

```bash
make
```

```bash
make run
```

```bash
make clean
```

- `make` compiles `src/*.c` into the `build/zombie_survivors` executable (`build/zombie_survivors.exe` on Windows).
- `make run` builds if needed and starts the game.
- `make clean` deletes the `build/` folder.

The Makefile detects whether it runs on Linux or Windows and picks the right libraries. On Windows it works from the w64devkit terminal, from MSYS2 and from `cmd`/PowerShell.

- If the `make` command does not exist on Windows, it may be called `mingw32-make`.
- If raylib is in a folder the compiler does not find on its own (for example, the release `.zip` from GitHub), pass that folder, which must contain `include/` and `lib/`:

```bash
make RAYLIB_DIR=C:/raylib-6.2_win64_mingw-w64
```

> **Important:** run the game from the project root. The `resources/` and `data/` folders are opened with relative paths. On Windows, double-clicking the `.exe` inside `build\` does not work: use `make run`.

### From VS Code

The `.vscode/` folder is set up for Linux (requires Microsoft's C/C++ extension). On Windows, the shortcuts below only work after adjusting the `gcc`/`gdb` paths and the executable name (`.exe`) in that folder's files:

- **Ctrl+Shift+B**: builds with `make`.
- **F5**: builds and runs the game in the debugger (gdb).
- **Ctrl+Shift+P → Tasks: Run Task**: offers `make run` and `make clean`.

## Project structure

```
projeto_final/
├── Makefile
├── src/
│   ├── main.c        entry point (only the main function)
│   ├── game.c        game logic, drawing and resources
│   └── scores.c      high score table and file reading/writing
├── include/
│   ├── game.h        game constants, structs and public functions
│   └── scores.h      high score structs and public functions
├── resources/        textures and sounds
├── data/             highscores.txt (saved ranking)
├── docs/             project guidelines (PDF)
├── img/              screenshots
└── build/            build output
```

## How it works

The game is a three-state machine (`enum GameState`):

```
ENTER_NAME ──Enter──▶ PLAYING ──HP = 0──▶ GAME_OVER
                         ▲                    │
                         └───────Space────────┘
```

- **`main.c`** opens the window and audio device and runs the `UpdateGame` → `DrawGame` loop until the game is closed.
- **`game.c`** keeps the whole state in a single `Game` struct passed by reference (no mutable globals). Enemies live in a dynamically allocated array that grows with `realloc` during the match.
- **`scores.c`** keeps the ranking in a sorted dynamic array and reads it from and writes it to `data/highscores.txt`, one `name;score` line per player.

## C concepts applied

| Concept | Where it is used |
| --- | --- |
| Input and output | `fgets`, `sscanf`, `printf`, `fprintf`, `snprintf`, keyboard and mouse input |
| Control structures | `switch` on the game state, `while`, `for`, `if/else` |
| Pointers | `Enemy *enemy`, `FILE *file`, `ScoreEntry *entry`, `char *name` |
| Dynamic memory | `malloc`, `realloc` and `free` for enemies and the ranking |
| Arrays and matrices as parameters | `DrawWalls(const float walls[][4], …)`, `DrawEnemies(const Enemy enemies[], …)` |
| Arrays, strings and matrices | `WALL_TRANSFORMS[12][4]` matrix, player name, messages |
| Structs | `Game` nests `Player`, `GameResources` and `ScoreTable`; passed by value and by reference |
| Files | `fopen`, `fgets`, `fprintf` and `fclose` for the ranking |
| Modularization | `main.c` + `.h`/`.c` pairs for `game` and `scores` |

Every failure to allocate memory, open a file or load a resource prints an error message.

## Notes

- `resources/music.mp3` is only a placeholder. If it is not a valid MP3, the game prints a warning and runs without music.

## Author

Moisés Bryan Carneiro Roja
