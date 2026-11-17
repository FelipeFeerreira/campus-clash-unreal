# Estado do Campus Clash

Medido em 17/11/2026, `main` em `b59e1b1`, arvore limpa. Nada aqui foi construido nem jogado nesta rodada.

| | Situacao |
| --- | --- |
| Codigo que compila | modulo `school` (`UnrealEditor-school.dll`, 17/11 03:02) |
| Sessao jogavel | **nao existe**: sem mapa, sem `Config/`, sem `Content/` |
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
| GameMode concreto | `AschoolGameMode`, `AschoolCharacter` e `AschoolPlayerController` sao `abstract` | Arcade |
| Sala em C++ | nao existe mapa; precisa de piso, paredes, luz, PlayerStart, bancada e sala de aula | Arcade |
| Entrada | so Enhanced Input, com `UInputAction*` nulos; sem IMC/asset nao anda | Arcade |
| HUD | so existe o widget do circuito; falta HUD em Canvas com titulo/teclas/estado | Arcade |
| Dados em runtime | `CalculusClassroom` so le DataTable; nao ha `.uasset` | Arcade (CSV -> `UDataTable` em runtime) |
| Config | nao existe `Config/DefaultEngine.ini` (GameMode + `/Engine/Maps/Entry`) nem `DefaultInput.ini` | Arcade (eu nao edito `Config/`) |
| Build + playtest | nenhum desde 17/11 03:02 | Arcade compila, Felipe joga |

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

Arcade cria `Game/CampusData`, `Game/CampusGameMode`, `Game/CampusCharacter`, `Game/CampusPlayerController`, `Game/CampusHUD` e os dois `.ini`, compila e abre a sala. Depois Felipe joga e decide os itens 1, 2 e 4. Se o `Entry` tiver GameMode proprio, a saida e `?game=/Script/school.CampusGameMode`, sem tocar em Content.
