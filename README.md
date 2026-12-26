<div align="center">

# 🎄✨ A Christmas Eve ✨🎄

### *Uma noite aconchegante de Natal em pixel art, feita em C++17 & raylib*

<p>
  <img src="https://img.shields.io/badge/C%2B%2B-17-9E2A2B?style=for-the-badge&logo=cplusplus&logoColor=FFF3B0" alt="C++17" />
  <img src="https://img.shields.io/badge/raylib-5.5-2D6A4F?style=for-the-badge&logo=raylib&logoColor=FFF3B0" alt="raylib 5.5" />
  <img src="https://img.shields.io/badge/Arte-Pixel%20Art%20480x408-D4A373?style=for-the-badge&color=B5651D" alt="Pixel Art" />
  <img src="https://img.shields.io/badge/Licen%C3%A7a-MIT-335C67?style=for-the-badge" alt="MIT License" />
</p>

<img src="docs/screenshots/title.png" alt="Tela inicial de A Christmas Eve" width="620" />

<br />

*É véspera de Natal, a neve cai lá fora e a casa já cheira a ceia.*<br />
*Ajude a menininha a passear pelos cômodos, trocar o disco na vitrola e enfeitar a árvore de Natal na sala com bolas, laços, sinos, estrela, pisca-piscas e presentes.* ❄️🎁

</div>

---

## 🌟 Galeria da Noite de Natal

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/screenshots/house.png" alt="Exploração da casa decorada" width="100%" />
      <br />
      <sub>🏠 <b>Exploração da Casa</b> — Ande pela sala, cozinha, quarto e banheiro e interaja com os detalhes natalinos.</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/screenshots/tree_decorated.png" alt="Estúdio de decoração da árvore de Natal" width="100%" />
      <br />
      <sub>🎄 <b>Decoração da Árvore</b> — Monte a árvore livremente com enfeites, luzes cintilantes e presentes empilhados.</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="docs/screenshots/tree_lights.png" alt="Aba de pisca-piscas coloridos" width="100%" />
      <br />
      <sub>✨ <b>6 Estilos de Pisca-Pisca</b> — Luzes multicoloridas, brancas, douradas, azul gelo, rosa e natalinas com brilho suave.</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/screenshots/tree_presents.png" alt="Aba de presentes sob a árvore" width="100%" />
      <br />
      <sub>🎁 <b>8 Caixas de Presentes</b> — Ordenação automática em profundidade (Y-sort) com animação ao colocar sob a árvore.</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="docs/screenshots/cutscene_house_dark.png" alt="Meia-noite com as luzes da casa apagadas" width="100%" />
      <br />
      <sub>🕰️ <b>Meia-Noite na Casa</b> — Ao esperar no relógio, as luzes da casa se apagam e apenas as luzes de Natal, a árvore e as velas brilham.</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/screenshots/cutscene_santa_window.png" alt="Papai Noel passando de trenó pela janela" width="100%" />
      <br />
      <sub>🎅 <b>Papai Noel na Janela</b> — Sua árvore decorada ilumina a sala escura enquanto o trenó com renas cruza a lua cheia lá fora!</sub>
    </td>
  </tr>
</table>

<details>
  <summary>💤 Ver cena final de ir nanar e tela de Configurações de Áudio</summary>
  <table>
    <tr>
      <td align="center" width="50%">
        <img src="docs/screenshots/sleep_ending.png" alt="Menininha nanando após o Papai Noel passar" width="100%" />
        <br />
        <sub>💤 <b>Hora de Nanar</b> — Só depois de enfeitar a árvore e ver o Papai Noel à meia-noite ela consegue finalmente dormir quentinha na cama.</sub>
      </td>
      <td align="center" width="50%">
        <img src="docs/screenshots/settings.png" alt="Menu de Configurações" width="100%" />
        <br />
        <sub>⚙️ <b>Configurações</b> — Controle independente de volume para efeitos sonoros e música.</sub>
      </td>
    </tr>
  </table>
</details>

---

## 🎀 Destaques do Jogo

| Recurso | Descrição |
| :--- | :--- |
| 🏠 **Casa Natalina Viva** | Cenário top-down em pixel art com animação de luzes e velas (`32_00`–`32_03`), colisões precisas de paredes/móveis e passagem entre cozinha, sala, banheiro e quarto. |
| 👧 **Menininha Animada** | Movimentação suave em 8 direções (velocidade normalizada) com sprite sheet de 4 direções e balões de fala aconchegantes ao inspecionar objetos. |
| 🎄 **Estúdio de Decoração** | **6 categorias** completas: 🪩 **Bolas** (6), 🎀 **Laços** (6), ⭐ **Estrelas** (2 com encaixe magnético no topo), 🔔 **Sinos** (6), 💡 **Luzes** (6) e 🎁 **Presentes** (8). |
| 🖌️ **Controles Intuitivos** | Arraste do menu lateral direto para os galhos **ou** clique para carimbar; máscara real da silhueta da árvore, reposicionamento, remoção com botão direito, **Desfazer (`Ctrl+Z`)**, **Limpar** e **Pronto!** com chuva de brilhos. |
| 🕰️ **Cutscene da Meia-Noite** | Depois de enfeitar a árvore, aproxime-se do **relógio da sala ou da cozinha** para esperar até **00:00**: badaladas tocam, as luzes da casa se apagam deixando apenas as luzes natalinas piscando, e **Papai Noel passa no trenó com renas** atrás dos vidros da janela ao som de sinos de trenó! |
| 💤 **Hora de Nanar** | Somente após enfeitar a árvore e ver o Papai Noel passar à meia-noite a menininha consegue ir **nanar na cama do quarto**, aconchegada sob o cobertor enquanto as luzes de Natal piscam pela casa. |
| 💾 **Salvamento Automático** | Sua árvore decorada é salva automaticamente em `save_tree.txt` e restaurada na próxima vez que abrir o jogo. |
| 🎵 **Trilha Sonora & Vitrola** | Trilha *Snow Theme* em loop com controle independente de volume de música e efeitos (`click.wav`) — e você pode interagir com a **vitrola na sala** para alternar entre a versão normal e a versão *slowed*! |
| 🖥️ **Pixel Art Nítido** | Renderização virtual fixa em `480×408` via `RenderTexture2D` com filtro *point* (vizinho mais próximo), janela redimensionável com *letterbox* e tela cheia (`F11`). |

---

## 🕹️ Controles

### 🧭 Na Casa (Exploração)
| Tecla / Ação | Função |
| :--- | :--- |
| `W A S D` ou `Setas` | Andar pela casa |
| `E` / `Espaço` / `Enter` | Interagir com a árvore de Natal, **relógio (esperar a meia-noite)**, **cama (ir nanar após a meia-noite)**, vitrola, ceia, portas e objetos |
| `Clique esquerdo na árvore` | Abrir o estúdio de decoração (quando estiver perto) |
| `ESC` ou `P` | Abrir o menu de pausa |
| `F11` ou `Alt + Enter` | Alternar tela cheia |

### 🎄 No Estúdio da Árvore
| Tecla / Ação | Função |
| :--- | :--- |
| `1` a `6` ou clique nas abas | Alternar entre Bolas, Laços, Estrelas, Sinos, Luzes e Presentes |
| `Arrastar` ou `Clique esquerdo` | Colocar enfeites nos galhos / alternar luzes e presentes |
| `Clique direito` | Remover o enfeite/presente sob o cursor (ou soltar o pincel atual) |
| `Shift + Arrastar` | Reposicionar um enfeite já colocado na árvore |
| `Ctrl + Z` | Desfazer a última ação |
| `ESC`, `E` ou botão `[X]` | Salvar e voltar para a sala |

---

## 🛠️ Como Compilar e Jogar

### Pré-requisitos
- Compilador C++17 (`g++` ou `clang++`) e `make`
- [`raylib`](https://www.raylib.com/) (instalado no sistema via `pkg-config` **ou** compilado localmente pelo próprio `Makefile`)

### 🐧 Linux (Arch / Ubuntu / Fedora)

```bash
git clone https://github.com/yan-vinicius-pimenta-silva/a-christmas-eve.git
cd a-christmas-eve
```

**Opção A — Usando o `raylib` do sistema (recomendado):**
```bash
# Arch Linux
sudo pacman -S raylib gcc pkgconf

# Ubuntu / Debian
sudo apt install libraylib-dev g++ pkg-config

make
./christmas_eve
```

**Opção B — Sem instalar `raylib` no sistema (compila `raylib 5.5` localmente com Wayland + X11):**
```bash
make setup-raylib
make
./christmas_eve
```

### 🪟 Windows (MSYS2 UCRT64)
```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib mingw-w64-ucrt-x86_64-pkgconf make
make
./christmas_eve.exe
```

---

## 📁 Estrutura do Projeto

```text
a-christmas-eve/
├── assets/
│   ├── casa com moveis.png          # Cenário completo da casa (480x408)
│   ├── personagem.png               # Sprite sheet 4x4 da menininha (32x32)
│   ├── click.wav                    # Efeito sonoro de interação
│   ├── font.ttf                     # Fonte com suporte completo a acentos PT-BR
│   ├── decorações_/                 # Árvore, menus, enfeites, pisca-piscas e presentes
│   └── snow_theme/Snow Theme/       # Trilha sonora Snow Theme (normal e slowed)
├── docs/screenshots/                # Capturas usadas neste README
├── src/
│   ├── main.cpp                     # Loop principal, janela e escala pixel-perfect
│   ├── game.hpp                     # Estados, entidades e declarações do jogo
│   └── game.cpp                     # Lógica da casa, editor da árvore, partículas e áudio
├── Makefile                         # Build automático (pkg-config ou raylib local)
├── LICENSE                          # Licença MIT
└── README.md
```

---

## 🎶 Créditos & Licença

- **Trilha Sonora (*Snow Theme*):** [Cleyton Kauffman](https://soundcloud.com/cleytonkauffman) — Licença [CC0 (Domínio Público)](assets/snow_theme/Snow%20Theme/readme.txt).
- **Código-fonte:** distribuído sob a [Licença MIT](LICENSE).

<div align="center">

---

### 🎅 Feliz Natal e boas festas! ❄️✨

</div>
