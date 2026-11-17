# Estado do Campus Clash

Medido em 17/11/2026, `main` em `880f31a`, arvore limpa antes da rodada. A sala passou a abrir: `ACampusGameMode` + `Config/DefaultEngine.ini` compilam e rodam. Desde 18:00 o GameMode tambem carrega os 5 CSVs de `DesignData/CampusClash` em `UDataTable` de runtime.

| | Situacao |
| --- | --- |
| Codigo que compila | modulo `school` (`UnrealEditor-school.dll`, 17/11 18:03, `Result: Succeeded`) |
| Sessao jogavel | **parcial**: `/Engine/Maps/Entry` + `ACampusGameMode` montam piso, 4 paredes, luz e PlayerStart; o pawn e o `ADefaultPawn` do motor. As tabelas de design carregam (5 de 5), mas ainda sem bancada, aula e HUD de texto |
| Prova em tela | `D:/Build/evidence/campus-clash-room-2026-11-17.png` (HighResShot do proprio motor), log `D:/Build/logs/campus-data-2026-11-17-1810.log`: `Game class is 'CampusGameMode'`, `CAMPUS sala: 7 atores montados` e `CAMPUS dados: 5 de 5 tabelas | perguntas=6 quadros=3 pecas=5 licoes=5 acessos=6` |
| Plano para ficar jogavel | [PLANO-FUNCIONAL.md](PLANO-FUNCIONAL.md) |

## Funciona (logica pronta, sem asset)

| Sistema | O que ja esta feito |
| --- | --- |
| Circuito | `CircuitManager` calcula V/R/I, nota e fases (montagem, aprovado, queimando, liberado); testes de automacao escritos |
| Bancada | `ACircuitWorkbench` monta 5 pecas e o extintor sozinha, com cubo do `/Engine`; `RunTest` grava a nota e tranca/libera portas |
| Painel do circuito | UMG montado em C++ (encaixar, testar, resetar), sem asset |
| Progresso | `UStudentProgress` salva melhor nota e reputacao |
| Calculo | `UCalculusLesson` faz intro, dificuldade, perguntas com tempo, quadro e nota; testes escritos |
| Interface do calculo | UMG em C++ (fala, opcoes, quadro, resultado) |
| Dados | 5 CSVs em `DesignData/` validos (UTF-8 sem BOM, cabecalhos batem com as structs) |
| Dados em runtime | **feito 17/11 18:00**: `UCampusData` (`Source/school/Game/CampusData`) monta uma `UDataTable` por CSV com parser proprio (aspas, CRLF, UTF-8, `FText` direto), sem depender do importador do editor. `ACampusGameMode::Data` carrega as 5 no `InitGame` e o log mostra uma linha de amostra por tabela; `FLessonRow` e `FCampusAccessRow` sao novos. Continua nao incluido em build empacotada (o CSV tem de viajar ao lado do exe) |
| Interacao | pegar/entregar item e estacao de estoque prontos (fora do caminho minimo) |

## Pendente (para abrir a sala)

| Item | Por que falta | Quem faz |
| --- | --- | --- |
| GameMode concreto | **feito 17/11**: `Source/school/Game/CampusGameMode.cpp` monta a sala em `InitGame` | Arcade |
| Sala em C++ | **parcial 17/11**: piso 40x40 m, 4 paredes, luz movel, PlayerStart virado para +Y e uma mesa de 3,2 m; falta bancada, porta e sala de aula de verdade | Arcade |
| Entrada | so Enhanced Input, com `UInputAction*` nulos; sem IMC/asset nao anda. O `ADefaultPawn` anda com as teclas do `/Engine/Config/BaseInput.ini` | Arcade |
| HUD | so existe o widget do circuito; falta HUD em Canvas com titulo/teclas/estado | Arcade |
| Dados em runtime | **feito 17/11 18:00**: `UCampusData` carrega os 5 CSVs em `UDataTable` no `InitGame`; **feito 18:55**: o GameMode nasce `ACalculusClassroom` e passa `Questions`/`Boards` a ele, entao a aula roda com as perguntas do CSV. Autoteste `-campuslesson` respondeu 2/2 perguntas faceis, resolveu o quadro e fechou com nota 100 | Arcade |
| Config | **feito 17/11**: `Config/DefaultEngine.ini` com `GlobalDefaultGameMode=/Script/school.CampusGameMode` e `/Engine/Maps/Entry`; falta `DefaultInput.ini` se quisermos teclas proprias | Arcade |
| Build + playtest | compila e abre a sala (17/11 17:40); ninguem jogou ainda | Felipe joga |

## Bloqueado / limitado por asset ausente

| Falta | Consequencia | Da para jogar assim? |
| --- | --- | --- |
| `M_CircuitTint` | pecas brancas, sem cor brilho | sim |
| `SKM_Manny_Simple`, `MM_Idle` | professor invisivel, sem animacao | sim, aula so texto |
| Niagara (fogo/spray) | fogo e um cubo vermelho pulsando | sim |
| `Lvl_Techridge` | botao "Campus" da aula nao viaja mais para um mapa inexistente: `LeaveToCampus` fecha a aula e devolve o controle na propria sala | sim |
| DataTables importadas | nenhuma: as 5 tabelas sao montadas dos CSVs em runtime (`UCampusData`), entao nao ha `.uasset` a importar | sim, o log confirma 5 de 5 |

## Depende de decisao do Felipe

| # | Decisao |
| --- | --- |
| 1 | Uma sala com circuito + calculo, ou dois niveis com porta |
| 2 | Aceitar as perguntas provisorias: so 2 por dificuldade (a aula pede 5) e `Medium_01` repete a resposta certa como errada |
| 3 | Aceitar o formato atual: `Config/` e `Source/` ja receberam as mudancas das rodadas de 17/11 (sala e dados), sem assets nem pacotes |
| 4 | Aceitar jogador invisivel e sala so com cubos/texto na primeira build |
| 5 | Empacotar `DesignData/` numa build Shipping (no editor nao precisa) |

## Nao verificado

- `/Engine/Maps/Entry` pode ter GameMode proprio no WorldSettings e ignorar o `DefaultEngine.ini`.
- Se mapa e cubos do `/Engine` entram numa build empacotada.
- Nesta rodada (18:55) a aula foi provada em sessao real `-game` com o autoteste `-campuslesson` (2/2 perguntas, quadro resolvido, nota 100) e por print da janela (`D:/Build/evidence/campus-clash-lesson-2026-11-17.png`, tela de introducao). Nao houve clique humano: `E`/mouse na interface e o botao "Voltar ao campus" nao foram exercitados, e a bancada de circuito continua fora da sala.

## Proximo passo

O jogador ja abre a bancada: `ACampusPlayerController` (concreto) da HUD e teclas ao `E`/`Esc`, e `-campusinput` prova a cadeia (`depois do E cursor=sim movimento_ignorado=sim`). Falta luz/material da bancada (sai preta porque `M_CircuitTint` nao existe), o corpo do jogador, o clique do mouse dentro do painel e decidir se a aula continua abrindo sozinha 1 s depois de entrar. Depois Felipe joga e decide os itens 1, 2 e 4. Se o `Entry` tiver GameMode proprio, a saida e `?game=/Script/school.CampusGameMode`, sem tocar em Content.

Nota de execucao: rodar o editor em `-game` pela linha de comando exige os diretorios `Binaries/Win64` dos plugins (`EnhancedInput`, `StateTree`, `GameplayStateTree`, `Niagara`) no `PATH`; sem isso o Windows devolve erro 126 ao carregar `UnrealEditor-school.dll`. Isso nao aparece ao abrir pelo launcher.
