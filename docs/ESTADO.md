# Estado do Campus Clash

Medido em 17/11/2026, `main` em `bd2ad5e`, arvore limpa antes da rodada. A sala passou a abrir: `ACampusGameMode` + `Config/DefaultEngine.ini` compilam e rodam.

| | Situacao |
| --- | --- |
| Codigo que compila | modulo `school` (`UnrealEditor-school.dll`, 17/11 17:39, `Result: Succeeded`) |
| Sessao jogavel | **parcial**: `/Engine/Maps/Entry` + `ACampusGameMode` montam piso, 4 paredes, luz e PlayerStart; o pawn e o `ADefaultPawn` do motor. Sem bancada, sem aula, sem HUD de texto |
| Prova em tela | `D:/Build/evidence/campus-clash-room-2026-11-17.png` (HighResShot do proprio motor), log `Saved/Logs/CampusClash.log`: `Game class is 'CampusGameMode'` e `CAMPUS sala: 7 atores montados` |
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
| Interacao | pegar/entregar item e estacao de estoque prontos (fora do caminho minimo) |

## Pendente (para abrir a sala)

| Item | Por que falta | Quem faz |
| --- | --- | --- |
| GameMode concreto | **feito 17/11**: `Source/school/Game/CampusGameMode.cpp` monta a sala em `InitGame` | Arcade |
| Sala em C++ | **parcial 17/11**: piso 40x40 m, 4 paredes, luz movel e PlayerStart; falta bancada, porta e sala de aula | Arcade |
| Entrada | so Enhanced Input, com `UInputAction*` nulos; sem IMC/asset nao anda. O `ADefaultPawn` anda com as teclas do `/Engine/Config/BaseInput.ini` | Arcade |
| HUD | so existe o widget do circuito; falta HUD em Canvas com titulo/teclas/estado | Arcade |
| Dados em runtime | `CalculusClassroom` so le DataTable; nao ha `.uasset` | Arcade (CSV -> `UDataTable` em runtime) |
| Config | **feito 17/11**: `Config/DefaultEngine.ini` com `GlobalDefaultGameMode=/Script/school.CampusGameMode` e `/Engine/Maps/Entry`; falta `DefaultInput.ini` se quisermos teclas proprias | Arcade |
| Build + playtest | compila e abre a sala (17/11 17:40); ninguem jogou ainda | Felipe joga |

## Bloqueado / limitado por asset ausente

| Falta | Consequencia | Da para jogar assim? |
| --- | --- | --- |
| `M_CircuitTint` | pecas brancas, sem cor brilho | sim |
| `SKM_Manny_Simple`, `MM_Idle` | professor invisivel, sem animacao | sim, aula so texto |
| Niagara (fogo/spray) | fogo e um cubo vermelho pulsando | sim |
| `Lvl_Techridge` | botao "Campus" da aula abriria mapa inexistente | sim, apontando para `/Engine/Maps/Entry` |
| DataTables | aula comeca sem perguntas | sim, se carregar os CSVs |

## Depende de decisao do Felipe

| # | Decisao |
| --- | --- |
| 1 | Uma sala com circuito + calculo, ou dois niveis com porta |
| 2 | Aceitar as perguntas provisorias: so 2 por dificuldade (a aula pede 5) e `Medium_01` repete a resposta certa como errada |
| 3 | Liberar Arcade para criar `Config/` e editar `Source/` (meu limite atual proibe os dois) |
| 4 | Aceitar jogador invisivel e sala so com cubos/texto na primeira build |
| 5 | Empacotar `DesignData/` numa build Shipping (no editor nao precisa) |

## Nao verificado

- `/Engine/Maps/Entry` pode ter GameMode proprio no WorldSettings e ignorar o `DefaultEngine.ini`.
- Se mapa e cubos do `/Engine` entram numa build empacotada.
- Nenhuma compilacao, PIE, teste de automacao ou print nesta rodada; os "funciona" acima sao leitura de codigo e de dados.
- Custos: 12 arquivos novos previstos (10 de C++ para 5 classes + `DefaultEngine.ini` e `DefaultInput.ini`), mais estes 2 docs.

## Proximo passo

Arcade cria `Game/CampusData` (CSV -> `UDataTable` em runtime), `Game/CampusCharacter`, `Game/CampusPlayerController` e `Game/CampusHUD`, poe a bancada `ACircuitWorkbench` e a `ACalculusClassroom` na sala e compila. Depois Felipe joga e decide os itens 1, 2 e 4. Se o `Entry` tiver GameMode proprio, a saida e `?game=/Script/school.CampusGameMode`, sem tocar em Content.

Nota de execucao: rodar o editor em `-game` pela linha de comando exige os diretorios `Binaries/Win64` dos plugins (`EnhancedInput`, `StateTree`, `GameplayStateTree`, `Niagara`) no `PATH`; sem isso o Windows devolve erro 126 ao carregar `UnrealEditor-school.dll`. Isso nao aparece ao abrir pelo launcher.
