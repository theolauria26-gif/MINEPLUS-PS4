# MINEPLUS PS4

Cliente nativo de exploração e sobrevivência para PlayStation 4, escrito em C++17 com SDL2 e OpenOrbis. O projeto tem identidade dark-fantasy própria; não depende do protótipo Godot legado.

## Estado real do projeto

- Cliente SDL2 com loop de jogo, renderização pseudo-3D por raycasting/height-field, minimapa e interface própria.
- Controles DualShock, teclado e mouse; movimentação, mineração, construção, combate e pausa.
- Salvamento manual por F5 ou pelo botão X no menu de pausa, além de autosave periódico e ao sair; o HUD confirma sucesso ou falha do salvamento manual.
- Ritmo de frames limitado a aproximadamente 60 FPS sem somar um segundo atraso quando o VSync já bloqueou a apresentação.
- Inventário de recursos, nove receitas, coleta, criaturas e salvamento local com migração de formatos antigos. A coleta por mineração e combate limita cada pilha a 9.999 unidades para evitar overflow e manter consistência com a validação dos saves.
- PCG determinístico com seed, FBM multi-octave, relevo, temperatura, umidade, oito biomas, continente/oceano e âncoras de estruturas.
- O cliente jogável ainda usa uma janela residente de 2048×2048 células. **O mundo jogável ainda não é infinito.**
- A camada de streaming já existe em módulos isolados: chunks 16×16, cache LRU de 81 chunks, journal limitado de alterações, consulta de voxels e adaptador `StreamedWorldGrid`. Esses módulos são compilados e testados, mas ainda não substituíram o armazenamento fixo usado pelo loop em `main.cpp`.
- `SaveCodec` versão 4 serializa seed, alterações de superfície/voxels, baús e os 32 slots do inventário por pilhas com checksum. As versões 1–3 continuam legíveis; saves antigos inicializam o inventário novo vazio. `WorldRuntime` já expõe o inventário e inclui os slots no snapshot, mas a migração do inventário legado do `main.cpp` e a conexão do loop principal com essa API ainda estão pendentes.
- Os testes de `SaveCodec` também verificam a atomicidade da leitura: quando checksum, tamanho ou conteúdo final são inválidos, o objeto `WorldArchive` fornecido pelo chamador permanece intacto, inclusive seed, edições, baús e inventário. Essa cobertura é executada pelo workflow nativo; ela não significa que o inventário legado de `main.cpp` já tenha sido migrado.

Não considere streaming infinito, prefabs 3D completos, animações esqueléticas ou compatibilidade Android como recursos concluídos nesta versão.

## Protótipo Godot e persistência de mundos

O projeto Godot é um protótipo separado do cliente C++ que gera o PKG de PS4. A persistência do protótipo agora usa `scripts/world_save.gd`, com formato versão 9 e leitura/migração dos saves anteriores (até a versão 8). O inventário do protótipo separa sete blocos construíveis de oito pilhas coletáveis, mantendo madeira bruta e tábuas como itens distintos; saves antigos são migrados preservando as pilhas existentes e preenchendo os novos espaços com zero. Picareta e machado de pedra têm durabilidade própria, persistida no save; o machado é fabricado com 2 Pedras + 2 Terras e permite colher troncos, enquanto a picareta continua necessária para pedra e tijolo. A fase do ciclo dia/noite também é persistida, então cada mundo retoma o horário salvo; saves legados sem esse campo começam na fase padrão. O codec valida e limita quantidades, coordenadas, inventário, durabilidade e fase do relógio; grava primeiro em arquivo temporário e mantém uma cópia `.bak` para recuperação se a gravação for interrompida ou o JSON principal ficar inválido.

O workflow Godot executa o projeto em modo headless, instancia o mundo streamed e roda testes de round-trip, saneamento de dados, rejeição de versões futuras e recuperação do backup. Esses testes cobrem o protótipo Godot, incluindo migração do inventário legado, persistência das oito pilhas, durabilidade do machado e do novo bloco de tábuas; não alteram nem substituem o codec de save do cliente nativo PS4.

A geração dos chunks Godot agora pré-amostra uma grade de 18×18 (chunk 16×16 + halo) e reutiliza as quatro alturas vizinhas na construção das faces laterais. Em um chunk sem edições, isso reduz o pior caso de até 1.792 chamadas repetidas de amostragem para 324, mantendo o limite de um chunk construído por frame e as coordenadas globais determinísticas.
Os controles virtuais de movimento, pulo, mineração e colocação agora aparecem apenas em dispositivos com a feature mobile e dimensionam botões/espaçamento pelo menor eixo da tela; teclado e mouse não recebem mais a sobreposição touch.
No mobile, o gesto de olhar usa somente o dedo que começou na zona superior direita da tela; o dedo precisa começar nessa área para mover a câmera, e os botões inferiores de quebrar/colocar/pular mantêm suas ações próprias. Tocar para olhar não dispara mineração acidentalmente. O roteamento da zona touch tem testes de limites e viewport no workflow Godot.


### Lobby e slots de mundo (Godot)

O botão **JOGAR** agora abre um lobby próprio antes de carregar a partida. Ele apresenta três slots locais com estado **Novo mundo**, **Aventura salva** ou **Arquivo não validado**. Para saves válidos, mostra seed, blocos construídos, alterações do terreno, total de itens e horário do último arquivo gravado. O slot 1 mantém o caminho legado `user://mineplus_world.json`; os slots 2 e 3 usam arquivos separados.

Mundos novos recebem seeds determinísticas distintas por slot (o slot 1 mantém a seed-base 4839201). A escolha do slot é gravada nas configurações antes da troca de cena; a tela de configurações não duplica essa escolha, que fica centralizada no lobby. Se um arquivo e seu backup existirem, mas nenhum puder ser validado, o botão de entrada fica bloqueado: o lobby não trata o arquivo corrompido como slot vazio e não oferece sobrescrevê-lo. Quando há backup válido, o codec existente tenta recuperá-lo antes de apresentar o slot.

### Inventário interativo e filtros (Godot)

O inventário do protótipo agora possui filtros **Todos**, **Blocos** e **Recursos**. A lista usa um catálogo central (`scripts/inventory_catalog.gd`) para manter estável a relação entre os oito itens, suas categorias e os tipos de bloco construíveis. Madeira bruta aparece apenas em Recursos, enquanto tábuas aparecem em Blocos; tocar/clicar em um bloco no inventário seleciona o tipo correspondente na hotbar. A madeira bruta não pode ser equipada como bloco e apresenta a orientação para transformá-la em tábuas na bancada. As durabilidades da picareta e do machado continuam visíveis no painel, separadas das pilhas.

O teste `scripts/tests/inventory_test.gd` verifica a ordem das oito pilhas, os filtros, os mapeamentos entre item e bloco, a rejeição de IDs inválidos e a seleção pela interface. O workflow Godot executa esse teste com Godot 4.3 headless junto aos testes de save, crafting e lobby. A validação automatizada não substitui a avaliação visual em telas touch reais. A primeira execução completa desse conjunto passou em [Godot 4.3 headless — workflow 45685280839](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/45685280839), incluindo importação do projeto, filtros e quick-equip, saves, receitas, lobby, controles touch e testes visuais.

### Fabricação transacional (Godot)

As quatro receitas do protótipo foram centralizadas em `scripts/crafting.gd`, separando as regras de fabricação da interface. Além de tijolos, picareta e machado, a receita de tábuas converte 1 Madeira em 4 Tábuas. A bancada apresenta os requisitos e desativa receitas sem materiais suficientes. Cada tentativa valida o inventário completo (oito pilhas limitadas a 999), a disponibilidade da ferramenta e o espaço da pilha de saída antes de consumir qualquer ingrediente. Tijolos, tábuas, picareta e machado usam a mesma transação: em caso de falha, nenhuma pilha ou durabilidade muda; em caso de sucesso, o novo inventário e a durabilidade da ferramenta são aplicados juntos e salvos. A fabricação retorna uma cópia do inventário, sem alterar a lista de entrada, o que também permite testar as regras sem instanciar a cena 3D.

O teste `scripts/tests/crafting_test.gd` cobre custos e resultados das quatro receitas, falta de materiais, pilha de saída cheia, ferramentas duplicadas, inventário inválido e ausência de mutação parcial; também verifica que o bloco de tábuas consome a pilha de tábuas, não a madeira bruta. O workflow Godot executa esse teste com Godot 4.3 headless junto aos testes de persistência e lobby. Isso valida a lógica de crafting, mas não substitui teste de interface/toque em aparelho físico.


## Fabricação nativa transacional

O cliente C++/SDL2 usa agora `ps4/native/crafting.hpp` e `crafting.cpp` como catálogo único das nove receitas exibidas na bancada. A validação verifica os 31 contadores do inventário, os ingredientes agregados e o espaço da pilha de saída (limite de 9.999) antes de alterar qualquer quantidade. A aplicação ocorre em uma cópia temporária e só substitui o inventário quando a transação inteira é válida; receita inexistente, inventário inválido, materiais insuficientes ou saída cheia deixam todas as pilhas intactas.

A integração preserva os mesmos índices de materiais e as mesmas quantidades das nove receitas anteriores. Toda fabricação bem-sucedida agora chama o salvamento imediatamente, inclusive receitas que não produzem barras de ferro; antes, algumas receitas dependiam do autosave de 30 segundos. A receita de barras continua atualizando o progresso da missão correspondente. O formato do save nativo permanece na versão 12, pois nenhuma estrutura persistida foi alterada.

`ps4/native/tests/crafting_tests.cpp` cobre as nove receitas, resultados e consumo, pilha de saída cheia, falta de ingredientes, índice de receita inválido e inventários nulos, curtos, negativos ou acima do limite. O teste é executado no workflow nativo com `-Wall -Wextra -Werror`. A compilação local deste módulo e do teste passou com Clang C++17; a build PS4 completa depende da execução do workflow com OpenOrbis.

## Inventário nativo por categorias

O inventário do cliente C++/SDL2 agora usa `ps4/native/inventory_catalog.hpp/.cpp` como catálogo único para as 25 entradas já persistidas. A tela pode filtrar **ALL**, **BLOCKS**, **MATERIALS**, **CRAFTED** e **LOOT** sem alterar índices, quantidades ou o formato do save. Blocos reúne grama, terra, pedra, madeira, musgo e darkstone; materiais reúne cristal, osso, minério de ferro, obsidiana, brasa e runa; itens fabricados reúne barras, núcleo de obsidiana, catalisador e runa antiga; loot reúne moedas, ervas, fragmentos e recompensas de masmorra/chefe.

Com o inventário aberto na página de itens, **Q/Z** alterna a categoria no teclado e **D-pad cima/baixo** faz o mesmo no controle. Os ombros continuam reservados para percorrer as receitas; na página de equipamentos, esses comandos não mudam o filtro. O catálogo expõe consultas limitadas e determinísticas, e uma categoria inválida retorna lista vazia ou o rótulo seguro ALL. Como a filtragem é apenas de apresentação, não foi necessária migração do save nativo versão 12.

`ps4/native/tests/inventory_catalog_tests.cpp` verifica as cinco contagens, a unicidade dos 25 índices, a ordem dos itens filtrados, categorias inválidas e a navegação circular. O workflow PS4 compila esse teste com C++17, `-Wall -Wextra -Werror`; a aprovação do workflow e da build EBOOT/PKG será registrada após sua execução.

### Navegação dos itens no inventário nativo (02/12/2026)

A tela de inventário do cliente C++/SDL2 agora permite selecionar visualmente um item dentro da categoria ativa. O cursor destaca a entrada e apresenta nome, quantidade atual e limite de pilha no painel inferior. A navegação é circular e não altera os contadores: **W/S** ou **setas cima/baixo** no teclado percorrem os itens; no DualShock, **D-pad esquerda/direita** percorre os itens, enquanto **D-pad cima/baixo** continua alternando as categorias. **Q/Z** continuam alternando categorias no teclado. Com o mouse, clicar numa aba troca a categoria, clicar num item seleciona-o, clicar numa receita seleciona-a e clicar no botão de fabricação executa a receita selecionada. A seleção é apenas estado de interface e não altera o formato do save versão 12.

ps4/native/inventory_catalog.hpp/.cpp expõe `normalize_selection` e `move_selection` para manter o cursor válido ao trocar de categoria, percorrer as extremidades e lidar com categorias inválidas sem acessar índices fora da lista. `ps4/native/tests/inventory_catalog_tests.cpp` cobre wrap-around, seleção nula, direção zero e categorias inválidas. O teste isolado do catálogo/seleção foi compilado e executado neste ambiente com Clang 17, C++17, `-O2 -Wall -Wextra -Werror` e também com AddressSanitizer + UndefinedBehaviorSanitizer; ambas as execuções passaram. O status dos commits não apresentou uma execução nova do workflow, portanto não declaro a build completa do EBOOT/PKG validada nesta rodada. A integração de teclado, controle e mouse em `main.cpp` foi conferida no repositório, mas não pôde ser compilada localmente porque as bibliotecas e os headers de desenvolvimento SDL2 não estão instalados neste ambiente; a interação por mouse ainda precisa de teste visual no jogo. Nenhuma execução nova do GitHub Actions foi retornada para os commits desta etapa. O último PKG registrado no README (workflow 46730303251, artefato 15531844519) é anterior a estas mudanças e não contém o cursor nem os novos cliques do inventário; não gerei nem reapresentei esse pacote como build desta rodada.

## Build PS4

O workflow [Build MINEPLUS PS4 PKG](.github/workflows/ps4-native.yml) baixa OpenOrbis v0.5.4, compila os testes portáveis, gera o EBOOT, cria o PKG e executa validações estruturais. O artefato `MINEPLUS-PS4-PKG` só é publicado se todas as etapas passarem.

Um build verde confirma a compilação e a validação do pacote, **não** a instalação nem a execução no console. O PKG precisa ser testado em um PS4 compatível antes de ser considerado funcional.

### Build local

Requisitos:
- OpenOrbis PS4 Toolchain v0.5.4;
- `clang++`, `ld.lld`, `make`, `python3`;
- .NET 6 e `PkgTool.Core`;
- `create-fself`, `create-gp4` e fontes dos módulos de compatibilidade exigidos pelo script.

Defina `OO_PS4_TOOLCHAIN` apontando para a pasta da toolchain e execute:

```bash
bash ps4/build-native.sh
```

O script interrompe o processo se faltar uma dependência, se o EBOOT não for convertido em SELF ou se a validação do PKG falhar. Ele não cria pacote vazio como fallback.

### Bloqueio verificado no ambiente atual

Em 01/12/2026, o container local foi verificado novamente: Godot, `ANDROID_HOME`/`ANDROID_SDK_ROOT`, `adb`, `sdkmanager`, Gradle, .NET, `OO_PS4_TOOLCHAIN`, `create-fself` e `create-gp4` estão ausentes. O runner do GitHub provisiona Godot 4.3 para o protótipo e OpenOrbis v0.5.4 + .NET 6 para o cliente nativo. O workflow [46730303251](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/46730303251), no commit `26e8fa46`, passou pelos testes C++ existentes e pelo novo catálogo de inventário, compilou o EBOOT, criou e validou estruturalmente o PKG e publicou o artefato ZIP `MINEPLUS-PS4-PKG` (5.978.579 bytes; artefato [15531844519](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/46730303251)), que contém `IV0000-MNPX00001_00-MINEPLUS00000001.pkg` com 6.619.136 bytes. O pacote não foi instalado nem executado em console físico, portanto ainda não é uma validação de funcionamento no PS4. Ele contém o cliente C++/SDL2 atualizado, incluindo os filtros do inventário nativo, mas não o protótipo Godot e seu lobby/controles touch. O protótipo não tem `export_presets.cfg` nem preset Android; sem Android SDK e templates de exportação não há APK. Para uma versão PS4 que reúna os sistemas Godot, ainda é necessário portá-los/integrá-los ao cliente C++ nativo ou obter uma solução legítima e compatível de exportação Godot para PS4; a pipeline OpenOrbis atual compila o cliente C++ existente. A validação final do PKG exige instalação e execução em um PS4 compatível.

Para concluir a etapa local, é necessário disponibilizar OpenOrbis v0.5.4, as ferramentas de empacotamento e dependências listadas acima. A validação final ainda exige instalar e executar o pacote em um PS4 compatível.

## Testes automatizados

O workflow executa testes C++ portáveis para:
- determinismo do PCG, coordenadas negativas, limites `int32` do espaço de coordenadas, fronteiras de chunks e estruturas subterrâneas;
- cache LRU, persistência de alterações e limites do journal;
- runtime, edição de voxels, exportação/importação e checksum de saves;
- adaptadores de mundo fixo e streamed.
- seleção dos três slots Godot, seeds distintas, classificação de saves inválidos e recuperação de backup no lobby.
- custos, saídas, limites de pilha, ferramentas duplicadas e rejeição segura de inventários inválidos nas receitas Godot.
- as nove receitas do cliente C++/PS4, consumo atômico, capacidade da pilha de saída e rejeição de inventário inválido.
- catálogo nativo de 25 itens, cinco filtros, índices únicos e navegação circular das categorias.

O workflow Godot também verifica o script e a cena do lobby (`scripts/world_lobby.gd` e `scenes/world_lobby.tscn`), a instanciação do mundo streamed, os testes de recuperação do codec de save versão 8 e migração da versão 7, as regras de entrada touch em modo headless e a tela de lobby/seleção dos três slots, incluindo seeds distintas e proteção contra sobrescrita de saves inválidos. Os testes não substituem teste de desempenho, controles e instalação no hardware PS4.

A validação mais recente deste conjunto, no commit `7250a8fa`, concluiu com sucesso em [Godot 4.3 headless — workflow 44940853195](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44940853195). Ela inclui o novo teste transacional das receitas, além dos testes de save, lobby e decorações.

## Estrutura principal

- `ps4/native/main.cpp`: loop SDL2 e gameplay atual.
- `ps4/native/pcg_world.hpp/.cpp`: geração procedural.
- `ps4/native/crafting.hpp/.cpp`: catálogo e aplicação transacional das nove receitas.
- `ps4/native/inventory_catalog.hpp/.cpp`: catálogo de itens e filtros do inventário nativo.
- `ps4/native/chunk_generator.hpp/.cpp`: geração de chunks determinísticos.
- `ps4/native/chunk_cache.hpp/.cpp`: cache LRU e journals de edição.
- `ps4/native/world_runtime.hpp/.cpp`: API de mundo streamed.
- `ps4/native/world_grid.hpp`: adaptador entre armazenamento fixo e streamed.
- `ps4/native/save_codec.hpp/.cpp`: snapshot versionado com checksum.
- `ps4/native/tests/`: testes C++ portáveis.
- `ps4/native/Makefile`: compilação do EBOOT.
- `ps4/build-native.sh`: geração e validação do PKG.
- `scripts/world_lobby.gd` e `scenes/world_lobby.tscn`: lobby local de seleção dos três mundos no protótipo Godot.
- `scripts/crafting.gd`: catálogo e transações de receitas do protótipo Godot.

Consulte [ps4/native/PCG.md](ps4/native/PCG.md) para a arquitetura procedural e as limitações atuais.


## Cavernas Primordiais
- Marcos subterrâneos podem gerar complexos determinísticos de cinco câmaras (núcleo central + quatro alas), conectadas por corredores em cruz.
- As salas têm piso e teto de DarkStone, com veios raros de cristal na área escavada; a geração usa seed e coordenadas globais para manter consistência entre chunks.
- Os testes portáveis verificam as quatro alas e a continuidade da geração. Isso ainda é geometria voxel procedural, não uma implementação final de renderização 3D, iluminação volumétrica, chefes ou decoração avançada.

## Último build automatizado
- Em 01/12/2026, o workflow [Build MINEPLUS PS4 PKG](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/46730303251) concluiu com sucesso para o código nativo do commit `26e8fa46`: testes portáveis, catálogo de inventário, EBOOT, PKG, validação estrutural e publicação do artefato ZIP `MINEPLUS-PS4-PKG` (5.978.579 bytes), contendo o PKG `IV0000-MNPX00001_00-MINEPLUS00000001.pkg` (6.619.136 bytes). A build não substitui teste de instalação/execução em console físico.
- A atualização documental desse marco também passou no workflow [de documentação](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44171215115).
- A melhoria visual `23fb65e3` acrescenta pequenas flores com caule, frondes e brilhos de micélio ciano no musgo; o workflow [correspondente](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44171985600) concluiu com sucesso.
- A etapa `db49876d`/`02653665`/`b054d82f` introduz árvores coníferas esparsas na tundra e em áreas úmidas das montanhas, com copas mais estreitas e testes de determinismo. O workflow final [44172801289](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44172801289) concluiu com sucesso: testes PCG, compilação do EBOOT/PKG, validação estrutural e upload do artefato `MINEPLUS-PS4-PKG` (5.978.576 bytes; artefato [14368597336](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44172801289)).
- Os workflows intermediários `44172738544` e `44172770796` falharam porque foram executados antes da atualização do teste que ainda esperava árvores somente em grama/musgo; a execução final com o teste corrigido passou. O pacote continua precisando de teste de instalação e execução em hardware PS4.
- [Acessar o último artefato validado](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44172801289)


- Atualização nativa mais recente: o workflow [44379732777](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44379732777), no commit `f9b85d84`, concluiu com sucesso testes portáveis, compilação do EBOOT/PKG, validação estrutural e publicação do artefato `MINEPLUS-PS4-PKG` (5.978.581 bytes; artefato [14463836288](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44379732777)). A validação não inclui instalação ou execução em console físico.
- A validação Godot mais recente, [44384221699](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44384221699), no commit `93f1f8e5`, instalou Godot 4.3 headless e passou pela importação/parsing do projeto, instanciação de `scenes/world.tscn` e testes de migração/recuperação do save versão 6. Ela inclui a nova madeira, durabilidade do machado e a interface de inventário com rolagem para telas estreitas.
- Em 20/11/2026, o workflow [44803837889](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44803837889), no commit `7f8f823f`, instalou Godot 4.3 headless e passou pela importação do projeto, recuperação do save versão 7, testes do lobby de três slots (save válido, arquivo corrompido, recuperação de backup e três cartões de mundo) e testes visuais determinísticos. O lobby é parte do protótipo Godot e ainda não está integrado ao cliente C++/PKG de PS4.

## Direção visual: materiais pixel-art

A direção visual usa pixel-art voxel dark fantasy, com materiais distinguíveis em vez de blocos de cor chapada. O renderer SDL2 ativo recebeu padrões ancorados nas coordenadas do mundo: grama com tufos e flores, terra em grânulos, pedra com juntas e fissuras, madeira com veios, folhagem em camadas, musgo com esporos, cristais facetados, osso estriado, areia ondulada, neve, gelo, lava, água animada, minério, obsidiana, metal e runas luminosas. O atlas de coordenadas atual reserva 21 materiais em uma grade de 8×4 células de 16×16 pixels (128×64 no total); ele ainda é um mapeamento CPU, não uma textura enviada à GPU.

O céu agora tem bancos de nuvens pixeladas que se deslocam com o vento, estrelas e ciclo solar/lunar. A amostragem horizontal do ray marcher passou de uma coluna a cada dois pixels para uma coluna por pixel. A superfície também recebe iluminação direcional aproximada pelas diferenças de altura, seguindo a posição do sol, e névoa de distância que mistura o terreno distante com a cor atual do céu.

**Limite visual importante:** a partida ainda usa o renderer SDL2 de colunas em perspectiva, não um renderer voxel 3D completo com shaders, iluminação dinâmica por voxel e malhas de chunks na GPU. As melhorias deixam o exterior mais definido e atmosférico, mas não significam que o MINEPLUS já alcançou a qualidade gráfica de Hytale. A próxima etapa estrutural é integrar o mundo em chunks, meshing, atlas e iluminação a um renderer 3D real, e depois avançar modelos, animações, áudio e comportamento de criaturas.


O atlas de coordenadas de materiais mede 128×64 pixels, com células de 16×16 (8×4) e 21 IDs sólidos mapeados. Ele ainda não é uma imagem de textura: a geração da imagem, o upload e a amostragem GPU permanecem pendentes. Os padrões visíveis atuais são desenhados proceduralmente pelo renderer SDL2.

**Limite visual importante:** a partida ainda usa o renderer SDL2 de colunas em perspectiva, não um renderer voxel 3D completo com shaders, iluminação dinâmica e malhas de chunks na GPU. Portanto, os novos padrões melhoram a leitura visual do renderer atual, mas não significam que o MINEPLUS já alcançou a qualidade gráfica de Hytale. A próxima etapa é evoluir para superfícies 3D reais, atlas com gutters, luz ambiente/direcional e modelos animados sem quebrar o jogo atual.


- A versão 7 do save introduziu a persistência da fase do ciclo dia/noite; a validação de migração da versão 6, round-trip, limites e fallback passou em [44596413847](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44596413847).
- O input touch foi corrigido nos commits `5f037535` e `c645483f`: somente o dedo que começou na zona de olhar controla a câmera; os botões inferiores continuam responsáveis por quebrar, colocar e pular. Os testes de zona, viewport e propriedade do dedo (multi-touch) passaram com Godot 4.3 em [44596776503](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/44596776503), commit de testes `c2a9aad3`.


### Tábuas e sétimo bloco construível (Godot)

O inventário do protótipo agora tem oito pilhas: os seis materiais/blocos anteriores, madeira bruta e tábuas. A receita **1 Madeira → 4 Tábuas** é transacional e verifica o limite de 999 antes de consumir o tronco. Tábuas formam o sétimo bloco construível, aparecem no sétimo espaço da hotbar e podem ser selecionadas pela tecla 7. A conversão entre tipo de bloco e pilha de inventário é explícita: o item 6 continua sendo madeira bruta, enquanto o bloco de tábuas usa o item 7; colocar e minerar tábuas não consome nem devolve madeira bruta por engano.

O save do protótipo avançou para a versão 8. Saves de versões 1–7 continuam legíveis; a migração de um save versão 7 preserva a madeira e cria a nova pilha de tábuas vazia. O codec também aceita o novo tipo de bloco colocado e preserva a seleção do sétimo espaço. Os testes de crafting e de round-trip/migração cobrem essas regras.

- A validação Godot do novo inventário, [45060840743](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/45060840743), no commit `7c552a46`, instalou Godot 4.3 headless e passou pela importação do projeto, migração e round-trip do save versão 8, quatro receitas (incluindo tábuas), mapeamento entre bloco e pilha, lobby de três slots e decorações 3D determinísticas. O bloco de tábuas está no protótipo Godot e ainda não está integrado ao cliente C++/PKG de PS4.

## Configurações persistentes e orçamento de chunks (23/11/2026)

O protótipo Godot agora centraliza a persistência das opções em `scripts/settings.gd` (`MineplusSettings`). As gravações são feitas como patches sobre o arquivo existente, em vez de criar um `ConfigFile` vazio: alterar FOV, qualidade, sensibilidade ou aparência não apaga a seleção do mundo, a opacidade da HUD nem chaves de outras versões. Se o arquivo estiver malformado, a interface informa o problema e recusa sobrescrevê-lo automaticamente.

A tela de configurações oferece limites de 30 FPS (economia), 60 FPS (equilibrado) e sem limite (PC). A opção sem limite é limitada a 60 FPS quando o jogo roda com a feature mobile. O perfil gráfico também controla a distância de streaming: baixa usa raio de 2 chunks; equilibrada, 3; alta, 4 no desktop. Em dispositivos mobile, os perfis equilibrado e alto ficam limitados a 3 chunks e o perfil baixo mantém 2. O raio de descarregamento conserva uma margem de um chunk para evitar descarte imediato na borda da área ativa.

- `scripts/main_menu.gd`: carrega/aplica o limite de quadros, expõe a opção e salva somente as seções alteradas.
- `scripts/world.gd`: aplica as opções ao iniciar a partida e configura o streaming conforme qualidade e plataforma.
- `scripts/chunk_streamer.gd`: raio de carga/descarregamento configurável, mantendo o orçamento de no máximo um chunk novo por frame.
- `scripts/tests/settings_test.gd`: verifica preservação de slot/HUD/chaves desconhecidas, proteção de arquivo malformado, limites de FPS e raios desktop/mobile.

A validação final desta etapa instalou Godot 4.3 headless e concluiu importação/parsing, teste das configurações, migração de saves, receitas, lobby e decorações no [workflow 45254441199](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/45254441199), commit `1a08207f`. As tentativas intermediárias `45254377418` e `45254404777` falharam por diferenças de maiúsculas/minúsculas nos nomes das variáveis do raio; a referência foi corrigida antes da execução final aprovada. A aprovação é de CI headless e não substitui medição de FPS, temperatura, consumo ou teste touch em aparelhos reais.

### Exportação verificada em 23/11/2026

No container local continuam ausentes Godot, Android SDK (`ANDROID_HOME`/`ANDROID_SDK_ROOT`), `adb`, `sdkmanager`, Gradle, .NET, OpenOrbis (`OO_PS4_TOOLCHAIN`), `create-fself` e `create-gp4`. A rede do container também não conseguiu resolver `github.com`; por isso a validação Godot foi feita pelo runner do GitHub Actions, que baixou e executou a versão 4.3 headless. Nenhum APK foi gerado nesta etapa. O protótipo Godot ainda não está integrado ao cliente nativo C++/PS4; nenhum PKG novo foi gerado por estas mudanças. A validação de um PKG continua exigindo instalação e execução em hardware PS4 compatível.

## Animação de primeira pessoa e sementes por slot (23/11/2026)

A apresentação do personagem recebeu uma primeira camada de animação procedural. Os dois braços visíveis em primeira pessoa agora acompanham o deslocamento horizontal com fases opostas, enquanto a intensidade é normalizada pela velocidade real do jogador. O movimento é deliberadamente contido: o deslocamento máximo calculado fica abaixo de 0,044 unidade e a rotação combinada abaixo de 5,4 graus. Em repouso, permanece apenas uma oscilação muito discreta. Isso não é um rig esquelético de corpo inteiro nem uma animação de terceira pessoa.

As quatro opções de aparência também ganharam punhos de manga com paletas próprias (verde musgo, vinho, azul ardósia e violeta), além da cor de pele já aplicada aos braços. A opção continua sendo persistida em `mineplus_settings.cfg` e é aplicada quando o mundo é iniciado.

Durante a revisão do lobby, foi corrigido um detalhe: os cartões de slots vazios 2 e 3 exibiam a seed do slot 1. Agora cada cartão informa a seed determinística do próprio slot. Os testes verificam separadamente as seeds dos três mundos, os limites do movimento dos braços, as fases opostas e a intensidade máxima.

- `scripts/world.gd`: referências dos braços, punhos coloridos por aparência e oscilação de caminhada/repouso.
- `scripts/tests/world_visual_test.gd`: limites e comportamento matemático da animação de primeira pessoa, junto dos testes touch e visuais existentes.
- `scripts/world_lobby.gd` e `scripts/tests/world_lobby_test.gd`: seed correta por cartão de mundo vazio.
- `.github/workflows/godot-check.yml`: passo visual identificado explicitamente para touch, animação e decorações.

A validação final no [workflow Godot 4.3 headless 45255511940](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/45255511940), commit `dfc21233`, instalou Godot 4.3, importou/analisou o projeto e passou pelos testes de configurações, persistência/migração, crafting, lobby (incluindo seed por slot), touch, animação de braços e malhas de decoração 3D. A execução é automatizada em Linux headless; não substitui teste visual em PC/celular nem medição de desempenho em hardware real.

Nenhum APK ou PKG foi produzido nesta etapa. O protótipo Godot continua separado do cliente nativo C++/PS4, e o ambiente local permanece sem Android SDK, templates de exportação, OpenOrbis e ferramentas PS4. A animação descrita existe apenas no protótipo Godot.

## Ferramentas exigidas ao desmontar blocos de madeira (24/11/2026)

A mineração de blocos construídos agora respeita a mesma regra de ferramenta usada para os recursos naturais: pedra e tijolos exigem picareta; madeira bruta e tábuas exigem machado. Antes desta correção, tábuas colocadas pelo jogador podiam ser removidas sem gastar durabilidade do machado, embora a madeira natural já exigisse essa ferramenta.

- `scripts/world.gd`: centraliza a resolução da ferramenta necessária a partir do item obtido e aplica consumo, animação e quebra de durabilidade também às tábuas colocadas.
- `scripts/tests/world_visual_test.gd`: cobre o mapeamento de pedra, tijolos, madeira, tábuas e blocos que não exigem ferramenta.
- Não houve alteração no formato do save: durabilidade das ferramentas e blocos colocados já são persistidos na versão 8.

A validação no [workflow Godot 4.3 headless 45468813439](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/45468813439), commit `31c99469`, instalou Godot 4.3, importou/analisou o projeto e aprovou os testes de configurações, migração/recuperação de saves, crafting, lobby, controles touch, animação e o novo mapeamento de ferramentas. É validação automatizada headless; não comprova interação em aparelho ou console físico.

Nenhum APK ou PKG foi gerado nesta etapa. A alteração pertence ao protótipo Godot, ainda separado do cliente C++/PS4. A exportação Android e a integração do protótipo ao cliente PS4 permanecem pendentes.


## Ferramentas equipáveis e persistência de equipamento (26/11/2026)

Picareta e machado agora são ferramentas selecionáveis, não ficam mais visíveis simultaneamente nem são usados automaticamente apenas por existirem no inventário. A mochila oferece três ações: **Mão livre**, **Picareta** e **Machado**; no teclado, as teclas **8**, **9** e **0** selecionam respectivamente picareta, machado e mão livre. No mobile, os mesmos controles ficam acessíveis pela interface do inventário.

Mineração de pedra/tijolo exige que a picareta esteja selecionada e tenha durabilidade. Madeira natural e tábuas colocadas exigem o machado selecionado. O sistema impede o golpe se a ferramenta correta não estiver equipada, informa o motivo e não consome durabilidade. Ao fabricar uma ferramenta, ela é selecionada automaticamente; quando quebra, a mão livre volta a ficar ativa e o modelo da ferramenta some da câmera. O inventário mostra a durabilidade e destaca o equipamento ativo.

- `scripts/equipment.gd`: regras puras para seleção, normalização, durabilidade e validação da ferramenta exigida.
- `scripts/world.gd`: botões de equipamento na mochila, atalhos 8/9/0, modelos de primeira pessoa exclusivos e validação antes de minerar blocos naturais ou construídos.
- `scripts/world_save.gd`: formato versão 9 salva a ferramenta selecionada. Saves até a versão 8 migram com mão livre; seleções inválidas ou ferramentas sem durabilidade são descartadas para não carregar um estado impossível.
- `scripts/tests/equipment_test.gd` e `scripts/tests/world_save_test.gd`: verificam ferramenta correta, ferramenta errada, ferramenta quebrada, saneamento e migração do save.

A validação final instalou Godot 4.3 headless no runner e passou pela importação/parsing, instanciação real de `scenes/world.tscn`, verificação dos controles e modelos de equipamento na cena, migração/recuperação do save v9, regras de seleção/durabilidade, inventário, crafting, lobby, touch, animação e decorações. Workflow [45887180834](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/45887180834), commit de código `b420075a`. A execução é headless e automatizada: não substitui teste visual de teclado/touch nem medição de desempenho em aparelho físico.

As alterações de equipamento e a nova verificação de inicialização da cena `world.tscn` são exclusivas do protótipo Godot e não alteram o conteúdo do PKG nativo existente. Nenhum APK ou PKG final foi produzido nesta etapa, para evitar publicar um artefato que não contenha os recursos recém-implementados.

## Animação de ações em primeira pessoa (27/11/2026)

A mineração e a construção no protótipo Godot agora compartilham uma pequena animação procedural de ação. Ao concluir uma colocação, quebrar um bloco do terreno ou desmontar um bloco construído, os braços fazem um movimento curto de avanço e retorno, sobreposto à animação de caminhada. O braço dominante executa o golpe principal e o braço de apoio faz um contramovimento menor. Isso também dá feedback visual ao usar a mão livre em materiais que não exigem ferramenta; picareta e machado mantêm seus próprios movimentos de ferramenta.

- `scripts/action_animation.gd`: funções puras e determinísticas para o envelope temporal e as poses dos braços, sem alocações por frame.
- `scripts/world.gd`: aciona a animação somente depois de uma interação válida; ações recusadas por falta de bloco, ferramenta, durabilidade ou espaço não iniciam o golpe.
- `scripts/tests/action_animation_test.gd`: verifica pose neutra no início/fim, pico no meio, limites do progresso e diferença entre braço dominante e braço de apoio.
- `.github/workflows/godot-check.yml`: executa o novo teste com Godot 4.3 headless.

A animação é uma camada procedural de primeira pessoa; não é rig esquelético, animação de corpo inteiro ou animação em terceira pessoa. Não altera o formato do save (continua versão 9) e ainda precisa de avaliação visual em PC e celular. Esta melhoria pertence ao protótipo Godot e não foi portada para o cliente C++/SDL2 que gera o PKG de PS4.


A validação desta animação foi concluída em [Godot 4.3 headless — workflow 46057927366](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/46057927366), no commit `e93cd84d`. O runner instalou Godot 4.3 e aprovou importação/análise, instanciação da cena jogável, configurações, migração e recuperação de saves, equipamentos, o novo teste de envelope/pose da animação, inventário, fabricação, lobby e controles touch/animações existentes. A execução anterior `46057871401` encontrou uma diferença de ponto flutuante no teste do ângulo neutro no fim do golpe (`sin(PI)` não é exatamente zero); o helper foi ajustado para retornar zero exato nas extremidades e a execução seguinte passou integralmente. Isso é validação automatizada headless, não avaliação visual em hardware.


## Hotbar com contagem e rolagem do mouse (28/11/2026)

A hotbar de sete blocos agora exibe a quantidade disponível em cada espaço, além do atalho numérico. Em larguras abaixo de 560 px, os nomes usam abreviações de três letras para evitar que os botões se sobreponham; em telas maiores, mostram o nome completo. A dica de cada botão informa o nome, a tecla correspondente e a quantidade no formato atual de pilha (limite de 999). Espaços vazios ficam visualmente atenuados, mas continuam selecionáveis para que o jogador possa escolher conscientemente um bloco sem estoque.

No desktop, a roda do mouse percorre os sete espaços: rolar para cima seleciona o anterior e rolar para baixo seleciona o próximo, com retorno circular entre o primeiro e o último. A rolagem só altera a hotbar durante a partida, quando o inventário está fechado e o jogo não está pausado; a rolagem sobre a interface continua disponível para o ScrollContainer do inventário. Os cálculos de rótulos, dicas e wrap-around ficam em scripts/inventory_catalog.gd, com testes em scripts/tests/inventory_test.gd; scripts/world.gd atualiza as quantidades após mineração, construção e fabricação.

Não houve alteração no formato do save (continua versão 9): a seleção continua persistida pelo sistema existente e a roda do mouse não cria estado adicional. A validação final instalou Godot 4.3 headless no runner do GitHub Actions e aprovou importação/análise, instanciação da cena jogável, configurações, saves, equipamentos, animação de primeira pessoa, inventário (incluindo rótulos/quantidades e wrap-around), fabricação, lobby e testes visuais/touch no workflow 46182071445 (commit a7d68a4a). As execuções intermediárias identificaram inferência de tipo insuficiente em uma variável de rótulo; a declaração foi tipada explicitamente antes da execução final aprovada. Esta validação é headless e não substitui teste visual em celular/PC.

Nesta execução, o container local não tinha Godot/Godot 4, Android SDK/ADB/SDK Manager, .NET, OpenOrbis, create-fself ou create-gp4. Nenhum APK ou PKG foi produzido. O trabalho de hotbar pertence ao protótipo Godot e ainda não foi portado para o cliente C++/SDL2 que gera o PKG de PS4; a instalação e execução do pacote em console físico também permanecem sem comprovação.


## Operações seguras de pilhas no inventário nativo

O módulo `ps4/native/inventory_stacks.hpp/.cpp` acrescenta operações puras para transferir quantidades entre slots, dividir uma pilha para um slot vazio e descartar quantidades. Os slots mantêm os índices do inventário/saves nativos (1–30); o índice zero é reservado. Toda operação valida o inventário completo e os limites de 9.999 antes de alterar qualquer valor. Falhas (slot inválido, origem vazia, destino cheio, quantidade inválida ou inventário corrompido) deixam o array sem alterações.

Este módulo é uma base testada para a próxima integração com os comandos da interface. **Ainda não está ligado aos cliques/atalhos do inventário**, e não altera o formato do save versão 12. `ps4/native/tests/inventory_stacks_tests.cpp` cobre transferências, divisão, descarte, slots reservados, capacidade, entradas inválidas e atomicidade. O Makefile inclui o módulo no cliente nativo e o workflow executa os testes portáveis com C++17, `-Wall -Wextra -Werror`; a aprovação da pipeline será registrada depois que o GitHub Actions terminar. Nenhuma build Android ou instalação em console é inferida desses testes.


### Identidade das pilhas do inventário nativo (04/12/2026)

A revisão das operações de dividir/transferir encontrou uma limitação estrutural: a implementação anterior guardava somente quantidades. Isso não era suficiente para mover itens com segurança, pois dividir uma pilha para um espaço vazio perdia o tipo do item e transferir para uma pilha ocupada podia misturar materiais diferentes. O módulo `InventoryStacks` agora usa `InventoryStack { item_id, count }`; slots vazios precisam ter ambos os campos zerados, slots ocupados precisam de identidade não-zero e contagem entre 1 e 9.999. Transferências só mesclam o mesmo `item_id`, destinos vazios herdam a identidade, divisões preservam o tipo e descarte zera a identidade quando a pilha esvazia. A suíte cobre explicitamente a tentativa de mesclar IDs diferentes e estados inconsistentes.

**Limite de integração:** o módulo de pilhas continua isolado e não foi conectado ao array legado de contadores nem ao codec de save versão 12. Não se deve afirmar que dividir/transferir/descartar já está disponível na interface do jogo ou persistido. A integração exige migrar o modelo de inventário e o formato de save de forma coordenada, com compatibilidade de leitura dos saves existentes.


### Verificação de conservação das pilhas (05/12/2026)

A suíte nativa de `InventoryStacks` ganhou uma varredura determinística para 12 IDs de item. Em cada caso, o teste transfere parte de uma pilha para um slot vazio, divide outra pilha e confere que a soma total permanece constante, que todos os slots ocupados preservam o mesmo `item_id` e que o estado final continua válido. Isso complementa os casos de borda existentes (mistura de IDs, destino cheio, slot reservado e inventário inconsistente), sem mudar a API ou o save legado.

O teste foi adicionado em `ps4/native/tests/inventory_stacks_tests.cpp` no commit `85e022c3`. A alteração foi publicada, mas **não foi compilada nem executada neste ambiente nesta rodada**; aguarda a pipeline nativa. O módulo continua isolado do inventário legado e não deve ser tratado como recurso já disponível na interface ou persistido no save versão 12.


### Adaptador de inventário legado (06/12/2026)

O módulo nativo isolado `InventoryStacks` agora reserva o slot zero e oferece 31 slots identificados (1..31), suficientes para representar sem deslocamento os 31 contadores do inventário legado. `from_legacy_counts` converte cada contador não-zero em uma pilha com ID estável (índice legado + 1); `to_legacy_counts` agrega pilhas divididas do mesmo item e rejeita totais acima de 9.999, IDs fora da faixa e estruturas inválidas. Ambas as operações usam candidato temporário e só substituem a saída quando toda a conversão é válida.

Os testes cobrem o primeiro e o último contador, round-trip dos 31 contadores, preservação após dividir uma pilha, rejeição de contagem acima do limite e falha sem alteração da saída. **Este adaptador ainda não foi ligado ao `stock`/codec do loop principal**: o save nativo versão 12 permanece inalterado até que a migração seja integrada e validada de ponta a ponta. O teste isolado precisa passar no CI antes de considerar a adaptação concluída.


### Validação do domínio de IDs do inventário nativo (07/12/2026)

A revisão do adaptador legado mostrou que o validador aceitava qualquer ID não-zero de 16 bits, embora a conversão de/para o inventário legado só suporte os 31 IDs estáveis (1–31). Isso permitia que um estado fosse considerado válido por transferências/divisões e só falhasse mais tarde ao serializar para o formato legado. `InventoryStacks` agora declara explicitamente `legacy_item_count`, `max_item_id` e o número de slots; `valid()` rejeita IDs fora do domínio suportado antes de qualquer operação mutável. A suíte inclui ID 32 e verifica que transferir/descartar sobre um inventário inválido não altera seus dados.

Esta é uma restrição deliberada do adaptador atual, não uma afirmação de que todos os IDs futuros do jogo já estejam mapeados. Para adicionar novos tipos, o catálogo e a migração deverão ser ampliados juntos. Os commits desta rodada atualizam o header, a implementação e os testes. A aprovação de compilação/CI ainda depende da execução do workflow após o push; nenhum Godot, APK ou PKG foi executado/gerado nesta alteração.


## Transferência parcial de pilhas nativas (08/12/2026)

O módulo `ps4/native/inventory_stacks.cpp` agora preenche a capacidade disponível do destino ao transferir itens. A quantidade movida é o menor valor entre o pedido, o estoque de origem e o espaço restante no destino. Assim, uma pilha de destino com 9.990/9.999 itens recebe nove itens de uma origem maior, em vez de rejeitar toda a operação. Uma transferência sem capacidade continua sendo recusada sem modificar os slots. Materiais diferentes nunca são combinados e a identidade do item é copiada quando o destino estava vazio.

`ps4/native/tests/inventory_stacks_tests.cpp` ganhou um caso para destino quase cheio e outro para confirmar que uma segunda transferência, após o destino atingir 9.999, falha sem mutação. O contrato está documentado em `inventory_stacks.hpp`.

**Limite atual:** o módulo de pilhas permanece isolado do inventário de 31 contadores usado por `main.cpp`. Esta mudança não altera o save nativo versão 12, não migra mundos e ainda não conecta ações de arrastar/dividir/descartar à interface. A suíte C++ específica e a pipeline PS4 precisam executar no GitHub Actions antes de considerar esta alteração validada; não foi feita build Godot, Android ou PKG nesta etapa.


### Cobertura adicional de IDs do inventário nativo (10/12/2026)

A suíte `ps4/native/tests/inventory_stacks_tests.cpp` agora percorre todo o domínio legado de IDs (1 a 31) em um round-trip individual: conversão para pilhas identificadas, divisão, transferência parcial de volta, descarte e conversão para os contadores antigos. A expectativa verifica a quantidade final exata para cada ID, incluindo os limites inferior e superior do catálogo. Esta alteração amplia a cobertura automatizada; não representa, por si só, uma execução local ou aprovação de CI. O cliente nativo ainda mantém os contadores legados em `main.cpp`; o adaptador de pilhas não está integrado ao loop de jogo nem ao save versão 12.


### Limite agregado do inventário nativo

A suíte C++ do módulo `InventoryStacks` também cobre o limite exato de 9.999 unidades por material distribuídas em múltiplos slots: o total no limite é aceito, pode ser convertido para os 31 contadores legados e continua válido após descartar uma unidade. Isso complementa a rejeição de totais agregados acima do limite. O teste foi adicionado ao workflow nativo; sua aprovação depende da execução do GitHub Actions após este commit.


### Consultas agregadas do inventário nativo (12/12/2026)

O módulo `InventoryStacks` agora expõe `count_for_item` e `capacity_for_item`. As consultas percorrem todos os slots, portanto a interface pode exibir o total de um material mesmo quando ele foi dividido em várias pilhas, além de mostrar quanto ainda cabe no limite legado de 9.999 unidades. Ambas rejeitam inventários inválidos e IDs fora do intervalo 1–31 sem sobrescrever o parâmetro de saída. O teste nativo cobre IDs sem ocorrência, slots múltiplos, capacidade restante, ID zero/fora do domínio e inventário inválido. O workflow PS4 já compila e executa `inventory_stacks_tests.cpp`; a aprovação desta alteração depende da execução do workflow após o commit. Essas consultas ainda não substituem o array `stock` usado pelo loop principal e não constituem integração da interface nem migração do save versão 12.


### Armazenamento atômico de coleta no inventário nativo (13/12/2026)

O módulo `InventoryStacks` agora oferece `store(slots, item_id, amount)` para inserir uma coleta sem perder itens. A operação valida o inventário e o ID (1–31), calcula primeiro o total agregado do material e rejeita pedidos que ultrapassem 9.999. Em seguida, trabalha numa cópia: preenche pilhas existentes do mesmo ID e, se necessário, usa um slot vazio. A cópia só substitui o inventário original quando toda a quantidade foi acomodada e a validação final passou; ID inválido, quantidade zero, capacidade insuficiente ou falta de slot deixam o estado original intacto.

`ps4/native/tests/inventory_stacks_tests.cpp` cobre coleta em múltiplas pilhas, chegada exata ao limite, recusa acima do limite sem mutação, criação de uma nova pilha para outro material e entradas inválidas. Esta API ainda é um módulo independente: não foi conectada à coleta do loop principal nem ao array `stock`, e não altera o save versão 12. Os testes foram adicionados ao código, mas precisam ser executados pelo workflow nativo; nenhuma execução Godot, Android ou PKG é reivindicada nesta alteração.

### Correção de teste de transferência parcial (2026-12-14)

A suíte nativa foi corrigida para respeitar a invariável global do inventário: a soma de todas as pilhas de um mesmo ID não pode ultrapassar 9.999. O cenário anterior tentava transferir entre pilhas cuja soma já era 10.070, portanto começava em um estado inválido e a operação deveria ser recusada. O caso válido agora usa 9 + 9.990 = 9.999 e solicita 20; a transferência move somente as 9 unidades existentes na origem. Um segundo caso confirma que o estado agregado acima do limite é rejeitado sem mutação. Esta correção é de teste/regressão e não altera a API nem o formato do save.


### Coleta nativa sem espaço livre (15/12/2026)

O teste de `InventoryStacks::store` agora cobre também a condição em que todos os 31 slots utilizáveis estão ocupados e o jogador tenta coletar um ID ainda ausente. A operação deve falhar sem sobrescrever itens existentes nem alterar qualquer slot. Esse caso complementa os testes de mesclagem, limite agregado de 9.999 e rejeição de quantidades inválidas. A cobertura é executada pelo workflow nativo; esta alteração não conecta ainda o módulo de pilhas ao loop de coleta em `main.cpp` e não altera o save versão 12.


### Compactação determinística de pilhas nativas (16/12/2026)

O módulo `InventoryStacks` agora expõe `compact(slots)`: consolida pilhas repetidas do mesmo ID no primeiro slot ocupado daquele item, mantendo a posição da primeira ocorrência, a quantidade total e os slots de outros materiais. A função valida o inventário antes de operar, monta o resultado em uma cópia e só substitui a origem depois da validação final. Inventários inválidos são rejeitados sem mutação; executar a compactação duas vezes produz o mesmo estado. A suíte nativa cobre dois IDs fragmentados em vários slots, preservação de outro material, round-trip para os contadores legados, idempotência e rejeição de slot reservado corrompido.

Esta é uma operação de organização disponível no módulo, não uma interface já ligada ao cliente: `main.cpp` ainda usa `stock` e o save nativo versão 12. O workflow nativo deve confirmar os testes e a recompilação EBOOT/PKG após os commits. Não houve execução local de Godot nesta alteração.



### Consumo atômico de recursos entre pilhas (17/12/2026)

O módulo nativo `InventoryStacks` agora oferece `consume(slots, item_id, amount)` para remover uma quantidade exata de um material mesmo quando ele está dividido em vários slots. A operação verifica primeiro a validade do inventário, o ID (1–31), a quantidade solicitada e o total agregado disponível. Depois consome em ordem crescente de slot numa cópia temporária; pilhas que chegam a zero são limpas e o estado só é aplicado quando toda a quantidade foi removida. Pedido acima do estoque, quantidade zero, ID inválido ou inventário inconsistente falham sem mutação.

A suíte cobre consumo que atravessa duas pilhas, preservação de outros materiais, limpeza do slot esvaziado, total restante e falhas atômicas por estoque insuficiente e entradas inválidas. Essa API prepara a futura integração de custos de fabricação ao inventário identificado, mas **ainda não substitui o array `stock` nem foi ligada às nove receitas do cliente em `main.cpp`**. O save nativo versão 12 permanece inalterado. O workflow PS4 executa o teste de pilhas com Clang C++17; sua aprovação e a geração de um novo EBOOT/PKG dependem da execução após estes commits. Nenhuma build Godot ou Android foi executada nesta etapa.

### Transação atômica de fabricação no inventário identificado (18/12/2026)

`InventoryStacks::craft` aplica custos e produtos de uma receita numa única transação sobre uma cópia do inventário. A API aceita listas de ingredientes e saídas, agrega entradas repetidas do mesmo ID, valida IDs e quantidades, consome os custos em ordem determinística e tenta armazenar todos os produtos. O inventário original só é substituído depois que todas as etapas e a validação final passam. Estoque insuficiente, receita inválida ou falta de capacidade para qualquer produto deixam todos os slots originais intactos.

A suíte `ps4/native/tests/inventory_stacks_tests.cpp` cobre uma receita com ingrediente repetido e ingrediente distribuído em várias pilhas, conferência de saldos e produtos, ingrediente insuficiente, ID inválido, ponteiro de saída nulo e falha de capacidade depois do consumo temporário. Esta API é uma primitiva transacional do módulo nativo; ela ainda **não está ligada às receitas existentes em `crafting.cpp` nem substitui `stock` em `main.cpp`**. O formato de save versão 12 não foi alterado. A execução do workflow C++17 deve confirmar os testes após este commit; não foi executada uma instalação local do Godot nem uma build Android nesta alteração.

### Additional native crafting edge cases (19/12/2026)

The inventory-stack test suite now covers recipes that consume and return the same item ID at the aggregate stack limit. This verifies that output capacity is evaluated after ingredient consumption on the temporary transaction candidate. It also covers multiple output entries with the same item ID and confirms their quantities are aggregated. These are portable C++ test cases added to the existing PS4 workflow; they are not reported as passing until that workflow executes on this commit. The native InventoryStacks module remains separate from the stock array used by the active main.cpp gameplay loop, so these tests do not imply that identified stacks are already integrated into the in-game UI or native save format.

### Troca de espaços no inventário nativo (20/12/2026)

O módulo `ps4/native/inventory_stacks.hpp/.cpp` agora oferece `InventoryStacks::swap_slots` para suportar a operação básica de arrastar/soltar: troca duas posições, inclusive quando uma delas está vazia, sem fundir pilhas nem alterar quantidades. A função rejeita o slot reservado zero, índices fora do intervalo, a mesma posição e inventários inválidos antes de modificar os dados. Isso fornece uma primitiva segura para uma futura interface de movimentação; **a troca ainda não está conectada aos eventos de mouse/controle do loop principal em `main.cpp`**.

`ps4/native/tests/inventory_stacks_tests.cpp` recebeu casos para troca entre materiais distintos, troca com slot vazio, reversão da operação e rejeição atômica de índices/inventário inválidos. O workflow nativo existente compila esse teste com C++17, `-Wall -Wextra -Werror`. Nesta alteração, o código e os testes foram publicados, mas não executei o compilador nem o workflow; a aprovação depende da execução do GitHub Actions. Godot, Android e PKG não foram gerados nesta etapa.


### Verificação de trocas entre espaços (21/12/2026)

A suíte nativa de `InventoryStacks` agora percorre todos os pares distintos entre os 31 slots utilizáveis e verifica que duas trocas consecutivas restauram exatamente o estado original. O caso alterna slots ocupados e vazios, validando a invariância após a primeira troca. Isso amplia a cobertura da primitiva `swap_slots` sem alterar a implementação nem o formato do save.

A execução GitHub Actions [50668194839](https://github.com/theolauria26-gif/MINEPLUS-PS4/actions/runs/50668194839), no commit anterior `5fa2caac`, terminou com sucesso em 20/12/2026: testes nativos, compilação EBOOT/PKG e upload do artefato `MINEPLUS-PS4-PKG` foram concluídos. O artefato daquela execução tem 5.978.575 bytes; isso não valida os testes adicionados depois nem comprova instalação em console físico. O novo teste exaustivo ainda aguarda uma execução CI no commit que o contém. Não foi executado Godot localmente nem gerado APK Android nesta etapa.

### Colocação por arrastar e soltar no inventário nativo (22/12/2026)

O módulo `InventoryStacks` ganhou `place_slot(slots, from, to)`, uma operação de colocação que concentra três comportamentos esperados numa interface de inventário: ao soltar numa posição vazia, move a pilha inteira; ao soltar sobre o mesmo material, agrega as quantidades e libera a origem; ao soltar sobre material diferente, troca as duas pilhas. A operação valida os índices, o slot reservado, a origem ocupada e o estado completo antes de confirmar uma cópia temporária, sem alterar o inventário em pedidos inválidos.

A suíte nativa agora cobre os três caminhos, valida o total após cada operação e verifica rejeições atômicas para origem vazia, índices inválidos, mesma posição e inventário corrompido. Essa API prepara uma futura interação de drag-and-drop, mas **ainda não está ligada aos eventos de mouse/controle de `main.cpp` nem ao save nativo**. O workflow PS4 compila os testes com C++17 e avisos tratados como erros; o resultado desta alteração depende da execução CI após os commits. Não foi executado Godot localmente nem gerado APK Android nesta etapa.


### Cobertura exaustiva da colocação de pilhas (23/12/2026)

O teste nativo de `InventoryStacks::place_slot()` percorre todos os pares distintos de espaços utilizáveis e valida os três destinos possíveis: espaço vazio (movimentação), item com o mesmo ID (fusão) e item com ID diferente (troca). Para cada par, verifica a identidade e quantidade resultantes, a validade do inventário e a reversibilidade da troca. Essa cobertura é do módulo de pilhas; ela não significa que a interface de inventário do loop principal já persista posições individuais. O cliente legado continua salvando contagens agregadas por material, então a integração visual e a migração de slots identificados continuam pendentes.

O teste foi adicionado ao workflow nativo, mas só deve ser considerado aprovado depois que uma execução de CI correspondente a este commit terminar com sucesso.


### Integração do crafting nativo com pilhas identificadas (24/12/2026)

`CraftingCatalog::craft` agora converte os 31 contadores legados em `InventoryStacks::Slots`, aplica custos e saída por `InventoryStacks::craft` e só copia os contadores de volta depois de validar a transação completa. Os índices públicos das receitas continuam zero-based e o adaptador faz a conversão explícita para IDs de item one-based; o arquivo de save nativo permanece na versão 12 e não muda de layout. A validação anterior da receita continua fornecendo os erros específicos de receita, inventário e ingredientes ausentes; a aplicação usa o motor de pilhas como autoridade para confirmar a operação.

O teste nativo de crafting agora compila junto com `inventory_stacks.cpp` e inclui uma verificação do caminho de integração e da rejeição atômica de inventário inválido. O workflow foi atualizado para linkar o novo módulo no executável de teste. Esta mudança integra o motor de pilhas à fabricação nativa, mas **não** transforma ainda os 31 contadores do save em 31 posições persistentes livremente rearranjáveis: a disposição individual das pilhas ainda não é salva e a interface não usa `place_slot` para arrastar/soltar. A compilação e os testes desta alteração serão considerados aprovados somente após o novo workflow terminar com sucesso.


### Recuperação de backup após sobrescrita (25/12/2026)

O codec do protótipo Godot agora mantém o arquivo `.bak` após uma gravação bem-sucedida. Antes, o backup era criado durante a rotação do arquivo principal, mas removido imediatamente após a troca do temporário; isso deixava sem proteção a maior parte do intervalo entre dois salvamentos. A nova regra conserva a última versão primária completa e só a substitui pelo backup na próxima rotação de um save. Se o arquivo principal for interrompido ou ficar inválido, `load_world()` pode restaurar essa versão anterior. O teste `scripts/tests/world_save_test.gd` cobre sobrescrita bem-sucedida, existência do backup, conteúdo da versão anterior e recuperação após corromper a nova primária. A validação Godot 4.3 headless é disparada pelo workflow `.github/workflows/godot-check.yml`; até a conclusão dessa execução, o teste é considerado adicionado, não aprovado.


### Correção do teste de ponte do crafting nativo (25/12/2026)

A primeira execução da integração do catálogo de receitas com `InventoryStacks` revelou uma falha no novo cenário de teste: a fixture preenchia índices de materiais diferentes dos declarados pela receita 0. O catálogo mantém índices legados baseados em zero; a ponte soma um para converter esses índices em IDs de pilha, sem deslocar os contadores do save. O teste foi corrigido para fornecer os materiais nos índices 3 e 4 e conferir a saída no índice 8. A falha anterior ocorreu no teste C++ da ponte, antes da compilação do EBOOT; não houve PKG novo nessa execução. A execução 788 foi iniciada para validar a correção.


### Sanitizers para inventário e fabricação nativos (26/12/2026)

O workflow `.github/workflows/ps4-native.yml` agora executa uma segunda compilação dos testes de `InventoryStacks` e `CraftingCatalog` com AddressSanitizer e UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`). A etapa mantém também os testes normais com `-O2 -Wall -Wextra -Werror`; os binários instrumentados usam `-O1 -g -fno-omit-frame-pointer` para facilitar a detecção de acessos inválidos e comportamento indefinido nos caminhos de movimentação, fusão, consumo e fabricação. Esta verificação suplementar só será considerada aprovada quando a execução do GitHub Actions deste commit terminar com sucesso. Ela não substitui testes no console, não altera o formato de save versão 12 e não significa que as posições individuais das pilhas já estejam persistidas.


## Persistência do inventário nativo (SaveCodec v4)

O arquivo de mundo nativo reserva agora um bloco versionado para os 32 slots de `InventoryStacks` (slot zero reservado + 31 slots utilizáveis). Cada slot grava explicitamente o ID em 16 bits e a quantidade em 32 bits, little-endian, sem serializar padding de struct. O CRC existente cobre também o inventário. A codificação rejeita slots inconsistentes, IDs inválidos e totais por item acima de 9.999.

O decoder continua aceitando versões 1, 2 e 3. Esses saves antigos inicializam o inventário novo vazio; a migração dos contadores de `main.cpp` para slots persistentes deve ser feita na integração do cliente, sem reinterpretar silenciosamente dados antigos. `WorldRuntime` expõe leitura e substituição validada do inventário e inclui os slots no round-trip. Isso prepara a persistência do módulo de mundo, mas ainda não substitui o salvamento diretamente usado pelo loop legado em `main.cpp`.

O teste nativo de save cobre round-trip com posições distintas, leitura de versões 1–3, rejeição de slots inválidos e quantidades acima do limite, checksum, truncamento e bytes extras. O teste de `WorldRuntime` também verifica substituição validada dos slots e restauração após `encode_save`/`decode_save`. Os alvos portáveis que compilam `save_codec.cpp` incluem explicitamente `inventory_stacks.cpp` para satisfazer a nova dependência. A aprovação depende do workflow acionado pelos commits.


### Correção de round-trip do inventário nativo (28/12/2026)

A leitura do SaveCodec v4 agora copia também os slots validados do snapshot temporário para o WorldArchive de destino. Antes, o decoder validava os slots serializados, mas deixava o inventário de destino no valor anterior (normalmente vazio). O teste de integração world_runtime_tests.cpp detecta essa regressão ao comparar o inventário após encode/decode. As versões anteriores continuam iniciando com slots vazios. A execução 791 revelou a falha na asserção de round-trip; a correção foi aplicada, mas depende de uma nova execução da CI para confirmação.

### Mutations transacionais no WorldRuntime (30/12/2026)

A API do cliente nativo agora expõe `transfer_inventory` e `craft_inventory` no próprio `WorldRuntime`. Cada operação trabalha sobre uma cópia dos 32 slots, valida a ação pelo módulo `InventoryStacks` e só publica o resultado quando a operação inteira é válida. Transferências inválidas, custos sem saldo ou falhas de capacidade deixam o inventário persistente inalterado. Os testes de `world_runtime_tests.cpp` cobrem transferência para slot vazio, fabricação bem-sucedida, rejeição sem mutação parcial e round-trip do estado resultante pelo SaveCodec v4. Essas APIs tornam a camada de runtime pronta para integração, mas ainda não substituem os contadores `stock` usados pelo loop legado em `main.cpp`; essa migração continua pendente.



### Correção de compilabilidade dos testes de WorldRuntime (31/12/2026)

A revisão do arquivo `ps4/native/tests/world_runtime_tests.cpp` encontrou uma sequência literal `\\n` no meio da instrução que verifica a contagem do item fabricado. Isso quebrava a sintaxe C++ antes de o teste de round-trip ser executado. A sequência foi substituída por uma quebra de linha real no commit `a5791f07d4abf2cd91086237ff6f30beb95bdec9`. A correção foi publicada, mas não é considerada validada por compilação: ainda é necessário obter uma execução concluída do workflow nativo para confirmar o resultado.

## API transacional completa do inventário no WorldRuntime (01/01/2027)

O adaptador nativo `WorldRuntime` agora expõe as operações de pilhas que já existiam em `InventoryStacks`: armazenar e consumir itens, transferir, trocar e posicionar slots, dividir pilhas, descartar quantidades e compactar duplicatas. Cada método trabalha sobre uma cópia candidata e só confirma a alteração após a validação, mantendo o estado anterior quando a operação falha. A fabricação transacional continua usando a mesma regra de confirmação.

`ps4/native/tests/world_runtime_tests.cpp` foi ampliado para exercitar esse ciclo pela API do runtime, conferir as quantidades agregadas e verificar que o inventário resultante sobrevive ao round-trip do SaveCodec v4. Essa camada de API é uma integração utilizável pelo gameplay, mas **ainda não significa que o loop SDL2 em `main.cpp` deixou de usar o array legado `stock`**: migração, sincronização e salvamento do inventário no fluxo de jogo permanecem pendentes. A aprovação dos testes depende da execução do workflow nativo para estes commits; não há resultado de CI presumido nesta alteração.


### Ponte de migração do inventário nativo

`WorldRuntime` agora expõe `import_legacy_inventory()` e `export_legacy_inventory()` como ponte validada entre os 31 contadores legados e os 32 slots identificados do `InventoryStacks`. A importação converte cada contador não zero para o slot correspondente e rejeita quantidades acima de 9.999 sem substituir o inventário atual. A exportação agrega pilhas divididas por ID e só substitui o destino quando todos os slots são válidos. Os testes portáveis de `WorldRuntime` cobrem round-trip, limite inválido e atomicidade. Esta ponte prepara a migração do `main.cpp`, mas ainda não significa que o loop de gameplay tenha deixado de usar `stock`.
