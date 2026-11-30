<div align="center">

<!-- Banner opcional no topo: substitua por docs/media/banner.png ou remova esta linha se preferir apenas título -->
<img src="docs/media/banner.png" alt="Banner RE4 UHD Dynamic HUD" width="100%" />

# RE4 UHD — Dynamic HUD

**HUD dinâmico inteligente estilo RE4 Remake, detecção de Aggro de inimigos, fade suave, proteção contra burn-in para monitores OLED e menu overlay <kbd>F9</kbd> em Dear ImGui para Resident Evil 4 (UHD v1.1.0).**

[![English](https://img.shields.io/badge/lang-English-blue?style=for-the-badge)](README.md)
[![Português (Brasil)](https://img.shields.io/badge/lang-Portugu%C3%AAs%20(BR)-green?style=for-the-badge)](README.pt-BR.md)
[![YouTube Showcase](https://img.shields.io/badge/YouTube-4K60%20Showcase-FF0000?style=for-the-badge&logo=youtube&logoColor=white)](https://www.youtube.com/watch?v=12MZDJBxhgI)
<!-- Descomente após publicar sua página no Nexus Mods:
[![Nexus Mods](https://img.shields.io/badge/Nexus%20Mods-Resident%20Evil%204-da8e35?style=for-the-badge&logo=nexusmods)](https://www.nexusmods.com/residentevil4/mods/YOUR_MOD_ID)
-->

![Versão do Jogo](https://img.shields.io/badge/RE4%20UHD-v1.1.0%20(Steam)-darkred?style=flat-square)
![Arquitetura](https://img.shields.io/badge/Arch-x86%20Native%20ASI-lightgrey?style=flat-square)
![Seguro para OLED](https://img.shields.io/badge/Monitor%20OLED-Anti%20Burn--In-00b894?style=flat-square)
![Compatibilidade](https://img.shields.io/badge/Compat%C3%ADvel-re4__tweaks%20%7C%20ReShade%20%7C%20DXVK-purple?style=flat-square)
![Sistema](https://img.shields.io/badge/OS-Windows%207--11%20%7C%20Steam%20Deck-0984e3?style=flat-square)
[![Licença: MIT](https://img.shields.io/badge/License-MIT-yellow?style=flat-square)](LICENSE)

[Funcionalidades](#gatilhos-inteligentes-e-recursos) •
[OLED e Imersão](#por-que-usar-o-dynamic-hud) •
[Exemplos](#quando-o-hud-aparece-vs-quando-some) •
[Demonstração](#demonstração-visual) •
[Perfis de Uso](#maneiras-de-usar-e-perfis-recomendados) •
[Instalação](#instalação) •
[Compatibilidade](#compatibilidade-e-solução-de-problemas) •
[Overlay e INI](#menu-in-game-f9-e-configuração) •
[Changelog](CHANGELOG.md)

</div>

---

O **RE4 UHD — Dynamic HUD** oculta automaticamente a barra de vida e munição no canto inferior direito durante a exploração calma e traz o HUD de volta suavemente (fade in / fade out linear) sempre que há combate, inimigo em alerta (aggro), mira, disparo, recarga, dano ou eventos com a Ashley — inspirado diretamente no sistema do **Resident Evil 4 Remake**.

> [!IMPORTANT]
> **Apenas o HUD de status é ocultado:** o anel de vida do Leon/Ashley, o ícone/contador de munição e o medidor da PRL 412. **Todos os textos de interação** (`Abrir`, `Pegar`, `Examinar`, `Chutar`, `Pular`), **mira telescópica (Scope)**, **Binóculos**, **Contador de Tempo e Pontos do The Mercenaries**, **Maleta/Inventário**, **Mercador**, **Mapa**, **Máquina de Escrever** e **Cutscenes** continuam **100% visíveis e intactos**.

---

## Demonstração Visual

<div align="center">

![Demonstração Principal Dynamic HUD](docs/media/demo-hero.gif)

*Exploração limpa → Inimigo alerta o Leon (HUD desperta no Aggro) → Combate → Fade-out suave quando a área fica segura.*

<br/>

<a href="https://www.youtube.com/watch?v=12MZDJBxhgI">
  <img src="docs/media/youtube-showcase.jpg" alt="Assistir ao Showcase Completo em 4K60 no YouTube" width="82%" />
</a>

*Clique na miniatura acima para assistir ao **Showcase Completo em 4K60 no YouTube** (Todos os Modos, Menu F9 com Pausa Nativa, RE4 HD Project 1.1, `re4_tweaks` e ReShade).*

</div>

<br/>

| RE4 UHD Original (HUD Fixo 100% do tempo) | Dynamic HUD (Exploração Limpa) |
| :---: | :---: |
| ![HUD Original Fixo](docs/media/compare-vanilla.png) | ![Dynamic HUD Limpo](docs/media/compare-dynamic.png) |
| *Elementos brilhantes (verde/azul/branco) travados sempre nos mesmos pixels.* | *Atmosfera limpa de survival horror — mantendo prompts de interação visíveis.* |

<details>
<summary><b>🎞️ Mais Clipes em Ação (Aggro de Inimigos, Perigo da Ashley, Menu F9 + Pausa Automática, Prompts de Interação)</b></summary>
<br/>

| Recurso em Ação | Prévia |
| :--- | :---: |
| **Gatilho por Aggro de Inimigos (Estilo RE4 Remake)**<br/>O HUD aparece automaticamente assim que Ganados, Zealots, Cachorros ou Regenerators entram em modo de ataque contra o Leon — antes mesmo de você mirar. | ![Demo Enemy Aggro](docs/media/demo-aggro.gif) |
| **Estado de Perigo da Ashley (DANGER Vermelho e Bloqueio Amarelo)**<br/>O HUD permanece visível enquanto a Ashley exibe o ícone vermelho de captura ou o ícone amarelo de bloqueio esperando o Leon pegá-la na escada/beirada, fazendo fade-out suave após ser resgatada. | ![Demo Perigo e Bloqueio Ashley](docs/media/demo-ashley-danger.gif) |
| **Overlay <kbd>F9</kbd> + Pausa Nativa do Jogo**<br/>Altere tempos e funções no meio da batalha. O jogo congela de forma nativa (sem conflitar com o <kbd>F1</kbd> do `re4_tweaks`) isolando mouse, teclado e controle. | ![Demo Overlay F9](docs/media/demo-overlay.gif) |
| **Prompts de Interação Sempre Visíveis**<br/>Avisos como `Open`, `Jump`, `Examine` e `Kick` continuam funcionando normalmente mesmo com o anel de vida escondido. | ![Prompts Preservados](docs/media/prompts-preserved.png) |

</details>

---

## Por que usar o Dynamic HUD?

### 1. 🛡️ Proteção essencial para monitores e TVs OLED / QD-OLED / WOLED (Anti Burn-In)
Telas OLED entregam o preto perfeito e contraste absurdo que Resident Evil 4 merece — **mas elementos de interface estáticos e saturados são o maior fator de desgaste desigual de subpixels e burn-in**.

- **Por que o HUD original do RE4 é um risco para OLEDs:** o conjunto circular no canto inferior direito fica travado exatamente nos mesmos pixels por 15 a 30+ horas de campanha, combinando cores de alta intensidade (arco verde/amarelo/vermelho, núcleo azul/ciano pulsante e dígitos brancos de munição).
- **Como o Dynamic HUD protege o seu painel:**
  - Durante exploração, backtracking, puzzles e coleta de itens (~70–85% do jogo), o tempo de exibição desses pixels estáticos cai para **0%**.
  - As transições em fade linear evitam choques bruscos de brilho.
  - Quer **zero pixels estáticos em qualquer circunstância** (mesmo com vida baixa)? Desmarque `Always On on Critical Health` no menu <kbd>F9</kbd> para que até o alerta vermelho desapareça suavemente fora de combate.

### 2. 🎥 Imersão Cinematográfica de Survival Horror (Para qualquer monitor)
Mesmo em monitores IPS, VA ou TN, remover o HUD permanente transforma completamente a experiência visual do jogo:

- **Sensação moderna de RE4 Remake:** caminhe pela Vila chuvosa, pelos salões do Castelo e pelos laboratórios escuros da Ilha sem um painel fixo no canto.
- **Informação na hora exata:** ao contrário de mods que desligam o HUD na marra via shader (escondendo avisos de porta/itens ou dificultando controlar munição), o Dynamic HUD entende o contexto do motor do jogo e só aparece quando importa.
- **Melhor para gravações, capturas e gameplays:** visual limpo sem sacrificar leitura tática na hora do tiroteio.

### 3. 🛡️ Feito para Estabilidade, Zero Dependências e 100% Seguro para Saves
- **Realmente Standalone:** não exige **nenhum ASI Loader externo, trainer, runtime extra ou outro mod** — compilado estaticamente (`-static`) dependendo apenas de DLLs padrão do Windows/UCRT.
- **Engenharia Anti-Crash:** usa *pattern scanner* AoB dinâmico (compatível com ou sem **Patch 4GB / LAA**) e validação de memória (`VirtualQuery`) antes de ler qualquer ponteiro da engine, sem jamais modificar arquivos originais do jogo ou `.sav`.
- **100% Save-Safe:** se quiser remover depois, basta apagar 3 arquivos em 5 segundos — zero risco de corromper saves ou o `bio4.exe`.

---

## Quando o HUD Aparece vs. Quando Some?

Você **nunca** joga "no escuro" sem saber sua vida ou munição — o HUD simplesmente surge na hora certa:

| 👁️ HUD Aparece / Fica Visível (`Fade In`) | 🌫️ HUD Desaparece / Fica Oculto (`Fade Out`) |
| :--- | :--- |
| **Mirar, atirar ou recarregar** qualquer arma ou arpão do barco *(inclusive com Reload Without Aiming do `re4_tweaks`)* | **Exploração calma e backtracking** em salas limpas, caminhos da Vila, corredores do Castelo ou laboratórios |
| **Inimigos em Aggro contra o Leon** — Ganados, Zealots, Soldados, Garradors, Verdugo, Novistadors, Regenerators, Colmillos acordados e Chefes | **Animais pacíficos e Mercador** — corvos, galinhas, vacas, peixes, morcegos, cobras e o Mercador são ignorados |
| **Trocar de arma ou alterar a contagem de munição** no pente | **Quebrar caixas e barris com a faca** — a Supressão Inteligente de Facadas evita acordar o HUD à toa *(mirar arma de fogo cancela na hora)* |
| **Levar dano, usar erva/spray ou estar em Vida Crítica** *(fixação contínua opcional via `Always On Critical`)* | **Puzzles, coleta e interação** — os avisos `Open`, `Pick up`, `Examine` e `Kick` continuam aparecendo perfeitamente na tela |
| **Eventos e Perigo da Ashley** — mudança de vida, comandos *Wait / Follow Me*, ícone vermelho `DANGER` (capturada) ou **ícone amarelo de bloqueio / espera na escada** *(até o Leon pegá-la no colo)* | **Ashley segura após o comando** — *Wait* normal no chão volta a ocultar após o delay e esconder na caçamba não trava o HUD aceso |

---

## Gatilhos Inteligentes e Recursos

O mod lê o estado real da engine sincronizado dentro de `IDSystem::move` — garantindo **zero flickering**, **zero conflito de threads** e **fade perfeitamente linear** em todos os elementos (inclusive na esfera azul central pulsante).

<details open>
<summary><b>Clique para ver todos os 9 gatilhos automáticos e recursos técnicos</b></summary>

| Gatilho / Recurso | Como Funciona |
| :--- | :--- |
| **🎯 Mira, Disparo e Recarga** | Mostra o HUD na hora ao mirar (`Kamae`), atirar, mirar arpão do barco ou recarregar (compatível inclusive com *Reload Without Aiming* do `re4_tweaks` e recarga automática). |
| **🔢 Troca de Arma e Munição** | Qualquer alteração no carregador ou troca de arma desperta o HUD e reinicia o tempo de permanência. |
| **🚨 Detecção de Aggro (`Show HUD on Enemy Aggro`)** | Detector estilo RE4 Remake (`cEmMgr`): acorda o HUD quando Ganados, Zealots, Soldados, Garradors, Verdugo, Novistadors, Regenerators, Iron Maidens, Colmillos (cachorros acordados), Plagas, Aranhas, Armaduras ou Chefes estão em combate contra o Leon — **ignorando corvos, galinhas, vacas, peixes, morcegos, cobras e o Mercador**. |
| **🩸 Dano, Cura e Vida Crítica** | Qualquer mudança no HP do jogador desperta o HUD. Com `Always On on Critical Health` ligado, o HUD fica fixo enquanto o HP está no vermelho crítico (se desligado, aparece rapidamente no dano/cura e torna a esconder). |
| **👧 Eventos e Comandos da Ashley** | Mostra o HUD quando a Ashley toma dano/cura, ao usar **Wait / Follow Me** ou se esconder, e mantém visível em estados de perigo (ícone vermelho de captura/DANGER ou ícone amarelo de bloqueio/espera para pular no colo). |
| **🗡️ Supressão Inteligente de Facadas** | Quebrar caixas e barris com a faca ou *quick-knife* não fica ativando o HUD à toa durante a exploração (mirar arma de fogo cancela a supressão na mesma hora). |
| **🔭 Scope, Binóculos e Menus Nativos** | Nunca briga com Sniper Scope, Binóculos, Maleta, Mercador, Máquina de Escrever, Mapa, Cutscenes ou Loading — devolvendo o controle original nesses momentos. |
| **🎛️ Overlay <kbd>F9</kbd> + Pausa Automática** | Menu em Dear ImGui aberto pelo <kbd>F9</kbd> que pausa o mundo usando as flags nativas do RE4, coordena sem bugs com o <kbd>F1</kbd> do `re4_tweaks`, isola mouse/teclado/controle e escala automaticamente até 4K/5K DSR. |
| **⚙️ Standalone e Sem Dependências Extras** | Funciona 100% sozinho, sem exigir `re4_tweaks` nem ASI Loaders de terceiros. Compilado estaticamente (`-static`) em um `.asi` único + proxy `winmm.dll` completo (192 exports). |

</details>

---

## Maneiras de Usar e Perfis Recomendados

Aperte <kbd>F9</kbd> a qualquer momento dentro do jogo para testar ao vivo (com o jogo pausado com segurança) e clique em **Save Settings**.

| Perfil de Uso | Enable | Always On Critical | Enemy Aggro | Hide Delay | Fade In / Out | Indicado Para |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| **RE4 Remake Balanceado *(Padrão)*** | ✅ | ✅ | ✅ | `2.0–3.5 s` | `0.15 s` / `0.40 s` | Campanha padrão unindo modernidade e segurança clássica de vida crítica. |
| **OLED Proteção Máxima (Zero Pixels Fixos)** | ✅ | ❌ | ✅ | `1.5 s` | `0.15 s` / `0.30 s` | Donos de OLED/QD-OLED que não querem o HUD travado na tela nem em vida amarela/vermelha fora de combate. |
| **Hardcore Survival Horror** | ✅ | ❌ | ❌ | `1.0–1.5 s` | `0.20 s` / `0.50 s` | Tensão pura sem alerta de Aggro: o HUD só aparece rapidamente ao mirar, recarregar ou levar golpe. |
| **Mercenaries / Ação Rápida** | ✅ | ✅ | ✅ | `5.0–8.0 s` | `0.10 s` / `0.30 s` | Mantém o HUD visível por mais tempo entre hordas, limpando só nas pausas. |
| **Modo Original (Desligar na Hora)** | ❌ | — | — | — | — | Restaura o HUD original 100% visível instantaneamente sem precisar remover arquivos. |

> [!TIP]
> **Joga no Controle (Xbox / DualSense / Sofá)?**  
> Todos os gatilhos funcionam nativamente via `XInput` e `PadRead`. Se quiser evitar abrir o menu por acidente depois de configurar tudo no <kbd>F9</kbd>, basta definir `ToggleKeyVK=0` no `DynamicHUD.ini`.

---

## Instalação

### Método A — Padrão / Standalone (Com ou sem `re4_tweaks`)
1. Baixe a versão mais recente na aba **[Releases](https://github.com/ThiagoLopes589/re4-dynamic-hud/releases/latest)**.
2. Localize a pasta onde fica o `bio4.exe` do RE4 Ultimate HD Edition:
   ```text
   ...\Steam\steamapps\common\Resident Evil 4\Bin32\
   ```
3. Extraia os arquivos diretamente dentro de `Bin32\` mantendo esta estrutura:
   ```text
   Bin32\
   ├── bio4.exe
   ├── winmm.dll                  <-- Proxy ASI Loader leve incluso
   └── scripts\
       ├── DynamicHUD.asi         <-- Plugin principal do mod
       └── DynamicHUD.ini         <-- Arquivo de configurações
   ```
4. Abra o jogo normalmente e aperte <kbd>F9</kbd> quando quiser personalizar.

> [!NOTE]
> **Já usa o `re4_tweaks` (`dinput8.dll`)?**  
> Pode manter o nosso `winmm.dll` junto com o `dinput8.dll` sem problemas! O `re4_tweaks` **não** carrega plugins da pasta `scripts\`, então o nosso `winmm.dll` faz esse papel sem nenhum conflito.

---

<details>
<summary><b>🔀 Método B — Já usa Ultimate ASI Loader ou outro mod usando <code>winmm.dll</code>?</b></summary>
<br/>

- **Se você já tem um ASI Loader instalado** (como o *Ultimate ASI Loader* em `winmm.dll` ou `dinput8.dll`):
  Você **não precisa** do nosso `winmm.dll`. Basta colocar apenas `DynamicHUD.asi` e `DynamicHUD.ini` dentro da sua pasta `Bin32\scripts\`.
- **Se sua `winmm.dll` pertence a outro mod (e não carrega arquivos `.asi`):**
  **Não basta apenas renomear o arquivo `winmm.dll`**, porque o Windows e o `bio4.exe` exigem que cada DLL de proxy exporte exatamente as funções da DLL original daquele nome.
  Em vez disso, utilize um ASI Loader (como o *Ultimate ASI Loader* x86) usando outro nome livre da tabela de importação do `bio4.exe` e coloque o `DynamicHUD.asi` + `DynamicHUD.ini` na pasta `scripts\`:

| Nome Alternativo de DLL | Compatibilidade no RE4 UHD | Observação |
| :--- | :--- | :--- |
| **`xinput1_3.dll`** | ⭐ **Melhor alternativa** | Pouquíssimas funções para encaminhar; quase nunca conflita com outros mods. |
| **`X3DAudio1_7.dll`** | ⭐ **Excelente** | Apenas ~2 funções exportadas; raramente ocupada por outros mods. |
| **`dinput8.dll`** | ⚠️ Boa *(conflita com `re4_tweaks`)* | Só use se você **não** usar o `re4_tweaks`. |
| **`d3d9.dll`** | ❌ Evite se usar ReShade / DXVK | Muito disputada por wrappers de vídeo e ReShade. |

</details>

<details>
<summary><b>🐧 Método C — Linux / Steam Deck (Proton + DXVK)</b></summary>
<br/>

No Steam (Linux ou Steam Deck via Proton), vá em **Propriedades → Geral → Opções de Inicialização** e adicione:

- **Dynamic HUD sozinho:**
  ```bash
  WINEDLLOVERRIDES="winmm=n,b" %command%
  ```
- **Dynamic HUD + `re4_tweaks` (`dinput8.dll`) + `ReShade`/DXVK:**
  ```bash
  WINEDLLOVERRIDES="winmm,dinput8=n,b" %command%
  ```
Sem o `WINEDLLOVERRIDES`, o Wine/Proton usa a `winmm` interna dele e ignora o `winmm.dll` local na pasta `Bin32\`.

</details>

### Desinstalação (Limpa e Instantânea)
O Dynamic HUD não altera nenhum arquivo original do jogo nem arquivos de save. Para remover completamente:
1. Apague `Bin32\winmm.dll` *(apenas se estiver usando o nosso proxy; mantenha caso outro mod utilize `winmm.dll`)*.
2. Apague `Bin32\scripts\DynamicHUD.asi`, `Bin32\scripts\DynamicHUD.ini` e, se existir, `Bin32\scripts\DynamicHUD.log`.

---

## Compatibilidade e Solução de Problemas

### Matriz de Compatibilidade

| Software / Mod / Versão | Status | Detalhes Técnicos |
| :--- | :---: | :--- |
| **RE4 Ultimate HD Edition v1.1.0 (Steam)** | ✅ **Suporte Total** | Baseado em padrões dinâmicos (AoB) para v1.1.0 (funciona com ou sem **Patch 4GB / LAA**). |
| **`re4_tweaks`** | ✅ **100% Compatível** | Testado em conjunto (`v1.9.1.0`). O Dynamic HUD sincroniza a pausa do <kbd>F9</kbd> e do <kbd>F1</kbd> bidirecionalmente — abrir e fechar ambos em **qualquer ordem** não trava a pausa e não quebra a câmera/mouse. Também detecta *Reload Without Aiming*. |
| **ReShade** | ✅ **Compatível** | Renderiza via interface `IDirect3DDevice9` lado a lado com o ReShade. *(Dica: **não** use shader do ReShade para esconder o HUD ao mesmo tempo — o Dynamic HUD faz isso nativamente preservando prompts de botão e recargas.)* |
| **DXVK (Vulkan)** | ✅ **Compatível** | A lógica principal roda na CPU antes da renderização, e o overlay <kbd>F9</kbd> faz hook na `vtable` ativa de `IDirect3DDevice9` criada pelo jogo, funcionando normalmente sobre a camada DXVK/Vulkan. |
| **RE4 HD Project (v1.1) / Packs de Textura** | ✅ **Compatível** | 100% compatível (testado ao vivo com o RE4 HD Project 1.1). |
| **Ashley Jogável / Separate Ways / Assignment Ada / Mercenaries** | ✅ **Compatível** | Adapta automaticamente limites de HP crítico e detecção de inimigos em todos os personagens e modos extras, preservando intactos o Timer e o Contador de Pontos do *The Mercenaries*. |
| **Windows 10 e Windows 11** | ✅ **Plug-and-Play** | UCRT já vem no sistema operacional; nenhuma instalação extra necessária. |
| **Windows 7 / 8 / 8.1** | ⚠️ **Exige UCRT** | O proxy `winmm.dll` importa apenas `KERNEL32.dll`, mas o `DynamicHUD.asi` utiliza o runtime UCRT (`api-ms-win-crt-*`). Requer **KB2999226** ou **Microsoft Visual C++ Redistributable 2015–2022 (x86)**. |
| **RE4 2007 (Ubisoft / Sourcenext)** | ❌ **Incompatível** | Executável e estruturas de memória completamente diferentes. |
| **Resident Evil 4 Remake (2023)** | ❌ **Não aplicável** | O Remake já traz opção de HUD dinâmico de fábrica. |

### Problemas Comuns (FAQ)

<details>
<summary><b>Clique para ver soluções rápidas</b></summary>

1. **Botão "Save Settings" dá erro ao gravar `DynamicHUD.ini`**
   - Se o jogo estiver instalado em `C:\Program Files (x86)\...`, o controle UAC do Windows pode bloquear gravação na pasta `Bin32\scripts\`. Dê permissão de escrita na pasta do jogo, abra o Steam como Administrador ou edite o `DynamicHUD.ini` manualmente.
2. **Erro de DLL faltando (`api-ms-win-crt-runtime-l1-1-0.dll`) no Windows 7 / 8 / 8.1**
   - Instale o pacote **32-bit (`x86`)** do [Microsoft Visual C++ Redistributable 2015–2022](https://learn.microsoft.com/pt-br/cpp/windows/latest-supported-vc-redist). Mesmo no Windows 64-bit, o `bio4.exe` é 32-bit e exige o **`vc_redist.x86.exe`**.
3. **Os filtros do ReShade deixam a janela do <kbd>F9</kbd> borrada ou colorida**
   - Como o nosso overlay desenha em `EndScene` e o ReShade aplica efeitos depois em `Present`, shaders de pós-processamento ativos (DOF, LUTs, Grain) passam por cima da janela enquanto o <kbd>F9</kbd> está aberto. Basta fechar o <kbd>F9</kbd> ou pausar os shaders temporariamente.
4. **O jogo abre normal, mas o <kbd>F9</kbd> não funciona e não cria `DynamicHUD.log`**
   - Confira se `winmm.dll` está na pasta **`Bin32\`** (junto ao `bio4.exe`) e **não** dentro de `scripts\`, e confirme se `DynamicHUD.asi` está em `Bin32\scripts\`. No Linux/Steam Deck, confira o `WINEDLLOVERRIDES`.
5. **O Windows Defender ou Antivírus sinalizou `winmm.dll` ou `DynamicHUD.asi`**
   - Mods nativos que injetam em outro processo e interceptam funções DirectX/engine sem certificado comercial pago frequentemente disparam falsos positivos heurísticos. Este projeto é **100% open-source**: você pode auditar todo o código em `src/` e `proxy/`, compilar por conta própria ou conferir o **SHA-256** oficial na aba Releases e os avisos em [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

</details>

---

## Menu In-Game (F9) e Configuração

### Controles ao vivo
- **Enable Dynamic HUD** — Liga/desliga o mod na hora (restaura o HUD original imediatamente ao desmarcar).
- **Always On on Critical Health** — Mantém o HUD visível direto enquanto Leon ou Ashley estiverem em vida crítica (vermelha).
- **Show HUD on Enemy Aggro** — Desperta o HUD assim que algum inimigo entra em alerta/ataque contra o Leon.
- **Hide Delay (`0.50 s` – `15.00 s`)** — Quantos segundos o HUD fica visível após o último evento.
- **Fade In (`0.00 s` – `3.00 s`)** — Duração da entrada suave (`0.00` = instantâneo).
- **Fade Out (`0.00 s` – `3.00 s`)** — Duração da saída suave (`0.00` = instantâneo).
- **Save Settings** — Salva a configuração atual direto em `Bin32\scripts\DynamicHUD.ini`.

### Referência manual do `DynamicHUD.ini`

```ini
[DynamicHUD]
; 1 = Ativado, 0 = Desativado (HUD original sempre visível)
EnableDynamicHUD=1

; 1 = Mantém o HUD fixo na vida crítica (vermelha), 0 = Esconde normalmente
AlwaysOnCritical=1

; 1 = Mostra o HUD ao entrar em combate / Aggro de inimigos, 0 = Desativado
ShowOnEnemyAggro=1

; Tempo (segundos) que o HUD fica na tela após o último gatilho (0.50 a 15.00)
HideDelaySeconds=3.5

; Duração (segundos) das animações de fade in e fade out (0.00 a 3.00)
FadeInSeconds=0.20
FadeOutSeconds=0.50

; Código Virtual Key (VK) para abrir o overlay (120 = F9, 0 = Desativado)
ToggleKeyVK=120

; 1 = Gera log de diagnóstico em scripts/DynamicHUD.log, 0 = Desativado
EnableLog=1
```

---

## 🛠️ Arquitetura Técnica, Construção e Compilação

Esta seção documenta em detalhes como o **RE4 UHD — Dynamic HUD** funciona por baixo dos panos e como cada desafio de engenharia na engine DirectX 9 do `bio4.exe` foi investigado e resolvido.

### Fluxo de Execução por Frame

```text
MainLoop do bio4.exe
  ├── LifeMeter::setLife()          -> Atualiza ícones de status da Ashley (bits de visibilidade markNo 0x1A..0x1E)
  ├── [HOOK] Pré-IDSystem::move()   -> Restaura col_A_100 nativo para as curvas Hermite da engine rodarem limpas
  ├── [ORIG] IDSystem::move()       -> Engine calcula animações pulsantes e hierarquia pai/filho de opacidade
  ├── [HOOK] StepDynamicHUD()       -> Avalia inputs, Aggro em cEmMgr, ícones da Ashley e máquina de estados de fade,
  │                                    escalando col_A_100 pós-move (e ligando m_disp_off apenas em alpha == 0)
  ├── IDSystem::draw()              -> Desenha o HUD suavemente sem popping ou flickering
  └── [HOOK] IDirect3DDevice9::EndScene()
        ├── Renderiza o overlay Dear ImGui F9 (escala DPI 720p–5K DSR) quando aberto
        └── Executa reconciliação bidirecional de pausa (flags_STOP[0]) e isolamento COM de input
```

<details open>
<summary><b>Clique para expandir os detalhes técnicos e como chegamos neste resultado</b></summary>

### 1. Como Resolvemos o *Popping* da Esfera Azul de Munição (Hook Síncrono Pós-`IDSystem::move`)
Nos protótipos iniciais (baseados em thread de *polling*), escrever `IDUnit::col_A_100` fora de sincronia brigava com o avaliador interno de curvas Hermite do jogo (`IDUnit::pAlphaCurve_13C`) e com a herança pai/filho de transparência — fazendo a esfera azul/ciano pulsante atrás da munição dar pequenos saltos ("popping") de opacidade no final do *fade-out*.
- **Solução adotada:** Interceptamos `IDSystem::move` de forma síncrona via MinHook (`__fastcall`). Imediatamente antes de chamar `oIDSystemMove`, restauramos o `col_A_100` nativo salvo de cada unidade de `IDC_LIFE_METER` (`0x21`), `IDC_BLLT_ICON` (`0x32`) e `IDC_LASER_GAUGE` (`0x34`). A engine calcula todas as curvas nativas intactas e, logo após `oIDSystemMove` retornar (antes de `IDSystem::draw`), aplicamos o multiplicador linear `fadeAlpha` (`0.0..1.0`), só acionando `m_disp_off_2C` ao atingir `0.0`.

### 2. Engenharia Reversa no `bio4.exe` para Gatilhos Contextuais
- **Pattern Scanner Dinâmico (AoB):** Todos os 17 ponteiros e rotinas (`pG`, `pPL`, `pAS`, `Cockpit`, `IDSystem`, `cEmMgr`, `KeyBtn`, `PadRead`, `IDSystem::move`, `gpD3DDevice`, etc.) são resolvidos em tempo de execução varrendo páginas coalescidas via `VirtualQuery` — imune a ASLR e ao **Patch 4GB / LAA**.
- **Detecção de Aggro (`cEmMgr`):** Percorre os slots ativos de inimigos (`beFlag & 0x601 == 0x01`, `hp > 0`, `statusFlag & 0x20`, `rno0` ativo) com regras específicas por arquétipo (`Ganados`/`Zealots`/`Soldados`, `Verdugo`/`Novistador`/`Regenerator`, `Colmillos` acordados com `rno1 != 3`, `Plagas`/`Aranhas`/`Armaduras`/`Chefes`), filtrando corvos, galinhas, vacas, peixes, morcegos, cobras, veículos e o Mercador (`emId == 0x18`, `emType == 6`).
- **Perigo e Ícone Amarelo da Ashley (`LifeMeter::setLife`):** O disassembly do `bio4.exe` (`0x5a2a50..0x5a2b43` e `0x75d040..0x75d0da`) revelou que o jogo atualiza a cada frame a flag de visibilidade (`be_flag_0 & 0x08`) das unidades `IDC_LIFE_METER` (`0x21`) quando a parceira é a Ashley (`*(uint8_t*)(pAS + 0x100) == 0x03`, excluindo o Luis Sera):
  - `markNo_3 == 0x1C`: ícone vermelho de `DANGER` / carregada (`STA_TAKEAWAY`) → gatilho contínuo.
  - `markNo_3 == 0x1B`: círculo amarelo de bloqueio com traço diagonal (esperando no alto de escadas/beiradas para o Leon pegá-la no colo, bloqueada ou trator) → gatilho contínuo protegido por `!STA_ASHLEY_HIDE`.
  - `markNo_3 == 0x1A` (*Wait* normal no chão) e `0x1E` (*Follow*) → intencionalmente ignorados para o HUD continuar ocultando normalmente em exploração calma.

### 3. Reconciliação Bidirecional de Pausa (`F9` ↔ `re4_tweaks` `F1`) e Isolamento de Input
- **Máquina de Estados de Pausa:** Ao abrir o `F9`, congelamos o mundo com a máscara nativa `GLOBAL_WK::flags_STOP[0]` (`0xFFFFFF3F`, preservando `SPF_ID_SYSTEM` e `SPF_DATAREAD_AT` para o HUD/overlay continuarem renderizando). Como o `re4_tweaks` utiliza `0xBFFFFF3F` (`SPF_CAMERA` limpo), `ReconcileStopFlags()` negocia a posse da pausa nos dois sentidos — abrir e fechar `F9` e `F1` em **qualquer ordem** nunca deixa o jogo travado pausado sem menu na tela.
- **Solução do Bug de Câmera Girando (DirectInput 8):** Bloquear leituras do DirectInput sem liberar o nível cooperativo e zerar acumuladores fazia o Leon girar infinitamente para a esquerda. A solução final faz `Unacquire` na instância `IDirectInputDevice8A` do mouse, troca temporariamente o nível cooperativo para `DISCL_NONEXCLUSIVE | DISCL_FOREGROUND`, intercepta os métodos da vtable COM por instância (`Acquire`, `SetCooperativeLevel`, `GetDeviceState`, `GetDeviceData`), `PadRead`, `XInputGetState` e `WndProc`, e limpa deltas residuais durante uma janela de transição de 4 frames / 70 ms ao fechar.

### 4. Proxy `winmm.dll` Limpo (192 Exports sem CRT) e Segurança de Memória
- `proxy/winmm_proxy.cpp` + `proxy/winmm.def` encaminha todos os 192 exports da `SysWOW64\winmm.dll` via *thunks* lazy thread-safe importando **apenas `KERNEL32.dll`** (zero dependência de CRT, fora do Loader Lock) e carrega `scripts\*.asi` em worker thread com suporte a `InitializeASI()`.
- `DynamicHUD.asi` é linkado estaticamente (`-static`) com MinGW-Clang UCRT (`GDI32.dll`, `USER32.dll`, `KERNEL32.dll`, `api-ms-win-crt-*`), validando ponteiros com `IsValidRange`/`SafeRead` (`VirtualQuery`).

### 5. Compilando do Código-Fonte (`llvm-mingw` x86 UCRT Clang)
1. Compile MinHook (`external/minhook/src/**`), Dear ImGui v1.88 (`external/imgui/*.cpp`), `src/main.cpp` e `src/overlay.cpp` para `i686-w64-mingw32`:
   ```powershell
   i686-w64-mingw32-clang++ -std=c++17 -O2 -Wall -Wextra -Isrc -Iexternal/minhook/include -Iexternal/imgui -c src/main.cpp -o build/obj/main.o
   i686-w64-mingw32-clang++ -std=c++17 -O2 -Wall -Wextra -Isrc -Iexternal/minhook/include -Iexternal/imgui -c src/overlay.cpp -o build/obj/overlay.o
   ```
2. Faça o link estático do `DynamicHUD.asi`:
   ```powershell
   i686-w64-mingw32-clang++ -shared -static "-Wl,--kill-at" -s -o build\DynamicHUD.asi build\obj\*.o -lgdi32
   ```
3. Compile o proxy `winmm.dll` (`proxy/winmm_proxy.cpp` + `proxy/winmm.def`) como DLL 32-bit apontando apenas para `kernel32`.

</details>

---

## 🤖 Metodologia de Desenvolvimento e Créditos

### Transparência de Construção (Orquestração Humana + Engenharia por IA)
Este projeto foi construído com total transparência por meio de um fluxo **Orquestrado por Humano e Codificado por Agente de IA**:
- **Orquestração, Direção de Produto, Requisitos e QA Real In-Game:** **Thiago Lopes** ([@ThiagoLopes589](https://github.com/ThiagoLopes589) • [YouTube (*Bobms-NwT)](https://www.youtube.com/@MyThiagogamer) • [Nexus Mods (BobmsNwT)](https://www.nexusmods.com/profile/BobmsNwT)) — idealizou o mod, definiu cada requisito de gameplay, proteção OLED e compatibilidade, encontrou bugs sutis testando diretamente no jogo (popping da esfera azul no fade, giro infinito do mouse, inversão de pausa entre `F1` do `re4_tweaks` e `F9`, ícone amarelo da Ashley na escada) e validou cada compilação na prática.
- **Implementação de Código, Engenharia Reversa e Documentação:** **Antigravity (Google Gemini)** — conduziu a análise de disassembly do `bio4.exe`, escreveu todo o código C++17 (`src/`, `proxy/`), realizou as compilações x86 PE32 e elaborou a documentação sob orquestração do Thiago.

### Bibliotecas Open-Source e Pesquisa Comunitária
- **[Dear ImGui (v1.88)](https://github.com/ocornut/imgui)** por Omar Cornut — Interface do menu overlay.
- **[MinHook](https://github.com/TsudaKageyu/minhook)** por Tsuda Kageyu — Biblioteca leve de hooking x86.
- **[re4_tweaks](https://github.com/nipkownix/re4_tweaks)** por nipkownix e contribuidores — Pesquisa comunitária do SDK do RE4 UHD v1.1.0 (`IDSystem`, `GLOBAL_WK`, `Cockpit`, `cEmMgr` e flags de estado).

---

## 📄 Licença e Avisos

Distribuído sob a **[Licença MIT](LICENSE)** (Copyright © 2026 Thiago Lopes). Direitos autorais de terceiros e avisos de redistribuição binária (Dear ImGui, MinHook, HDE32/HDE64) estão detalhados em **[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)** e no **[CHANGELOG.md](CHANGELOG.md)**.
