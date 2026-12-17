# Instâncias do SSP-USPrC

Guia das instâncias deste repositório: o que cada conjunto contém, como os arquivos
são formatados, o que significa cada campo e o que a validação encontrou neles.

O problema é o **SSP-USPrC** — *Scheduling and tool Switching Problem with Unsupervised
Production and Reentrant Chains*: máquinas paralelas idênticas, cada operação exige um
conjunto de ferramentas que precisa estar no *magazine* da máquina, o *magazine* tem
capacidade limitada, parte do dia roda sem operador (turno não supervisionado, em que
não se pode trocar ferramenta), algumas operações são prioritárias e alguns jobs são
reentrantes (voltam à produção para uma segunda operação).

---

## 1. O que tem aqui

| conjunto | pasta | instâncias | formato | operações | máquinas | horizonte |
|---|---|---|---|---|---|---|
| Reconstruídas | `BaseInstances/{2M1,6M1,6M2}` | 37 | `.ssp` | 5 – 1.401 | 2 ou 6 | 7 dias |
| *Same Toolset* | `MyInstancesSameToolSets` | 42 | `.csv` + `.dat` | 15 – 1.236 | 2 ou 6 | 1 – 11 dias |
| *Different Toolset* | `MyInstancesDiferentToolSets` | 42 | `.csv` + `.dat` | 15 – 1.236 | 2 ou 6 | 1 – 11 dias |
| IPMTC II | `BeezaoRaw/IPMTC-II` | 1.440 | `.PMTC` | 50, 100 ou 200 | 3 – 10 | — |
| IPMTC I | `BeezaoRaw/IPMTC-I` | 1.440 | `.PMTC` | — | — | — |

A pasta `Consolidated/{SameToolSets,DiferentToolSets}` (42 instâncias cada) traz **as
mesmas instâncias** dos dois conjuntos `MyInstances*`, no formato `.ssp` de arquivo único,
que dispensa a tabela de ferramentas e o `.dat`. Os resultados publicados saíram dos
`.csv`, mas o conteúdo é o mesmo, conferido campo a campo — veja a seção 3.2.

Até dezembro de 2026 as reconstruídas e o `Consolidated` estavam em **dois** formatos de
arquivo único diferentes, que nem a ordem dos campos compartilhavam. O `.ssp` unificou os
dois; `scripts/instances/convertInstances.py` fez a conversão e documenta o formato.

Arquivos de apoio, **necessários** para os dois conjuntos `MyInstances*`:

| arquivo | o que é |
|---|---|
| `Processed/ToolSetInt.csv` | a tabela de conjuntos de ferramentas: 3.464 linhas, `id;ferramenta;ferramenta;…`. Os `.csv` das instâncias só guardam o **id**; sem esta tabela eles não dizem nada. Os `.ssp` não precisam dela. |
| `Processed/ToolMap/ToolSetMappingAll.json` | de onde vêm os inteiros: mapeia os 9.277 códigos `TA…` originais para 1, 2, 3, … |
| `Processed/{250,750,1000}.csv` | os jobs reais, por caso-base, de onde os geradores sorteiam |
| `Processed/UnusedToolSetsClean.csv` | conjuntos de ferramentas não usados nos jobs reais, usados para gerar as instâncias maiores |
| `Raw/` | as planilhas originais de Dang et al. e os resultados do Beezão (veja a seção 7) |

---

## 2. O problema em uma página

Cada **operação** pertence a um **job**. Um job tem uma ou duas operações: com duas, ele é
**reentrante** — a operação 1 só pode começar depois que a 0 terminar.

Uma operação exige um **conjunto de ferramentas**. A máquina só processa a operação se
todas as ferramentas do conjunto estiverem no seu *magazine*, que comporta `CAPACITY`
ferramentas ao mesmo tempo. Trocar ferramenta exige operador, e o turno não
supervisionado começa em `UNSUPERVISED_MINUTS` minutos de cada dia e vai até o fim do
dia: dentro dele a máquina continua processando, mas com o *magazine* congelado.

A **função objetivo** que o repositório maximiza é

```
F = 30 × operações finalizadas
  −  1 × ferramentas inseridas          (cada ferramenta que entra no magazine)
  − 10 × instâncias de troca            (cada parada para trocar, qualquer que seja o nº de ferramentas)
  − 30 × operações prioritárias não finalizadas
```

Os quatro pesos são configuráveis na linha de comando (`--PROFITYFINISHED`,
`--COSTSWITCH`, `--COSTSWITCHINSTANCE`, `--COSTPRIORITY`).

**Nem tudo cabe no horizonte, e isso é de propósito.** Nos conjuntos *Same* e *Different*
a carga de processamento mediana é 118% da capacidade das máquinas no horizonte, e 33 das
42 instâncias de cada conjunto passam de 100%. É o que obriga o método a escolher o que
finalizar — e é por isso que o termo de operações finalizadas domina a função objetivo.
Nas reconstruídas a ocupação mediana é só 10%: ali o horizonte quase nunca aperta, e o que
decide o resultado são as trocas.

---

## 3. Formatos de arquivo

São três: o `.csv` + `.dat` dos conjuntos *Same/Different*, o `.ssp` de arquivo único das
reconstruídas e do `Consolidated`, e o `.PMTC` do *benchmark* do Beezão.

### 3.1 `MyInstancesSameToolSets` e `MyInstancesDiferentToolSets` — `.csv` + `.dat`

Cada instância são **dois arquivos de mesmo nome**, um `.csv` com as operações e um `.dat`
com os parâmetros. Os dois precisam estar lado a lado: o carregador deriva o caminho do
`.dat` trocando a extensão do `.csv`. Além deles, a tabela `Processed/ToolSetInt.csv`.

`n=75,p=0.24,r=0.5,t=650,v0.csv`:

```
Job;Operation;ToolSet;Processing Time;Priority
0;0;89;147;1
0;1;89;66;1
1;0;3238;98;1
```

| coluna | significado |
|---|---|
| `Job` | id do job. Duas linhas com o mesmo `Job` = job reentrante. |
| `Operation` | `0` ou `1`. A `1` só existe em job reentrante e depende da `0`. |
| `ToolSet` | **id** na tabela `Processed/ToolSetInt.csv`, não a lista de ferramentas. |
| `Processing Time` | duração em minutos. |
| `Priority` | `1` = prioritária (não finalizá-la custa 30), `0` = comum. |

`n=75,p=0.24,r=0.5,t=650,v0.dat`:

```
CAPACITY 80
MACHINES 2
DAYS 2
UNSUPERVISED_MINUTS 720
```

`DAYS` vira horizonte em minutos (`DAYS × 1440`). `UNSUPERVISED_MINUTS` é o **minuto do dia
em que o turno não supervisionado começa** — 720 é meio-dia.

**São estes os arquivos de onde saíram os resultados publicados**, e é por isso que ficam
como estão. Quem quiser um arquivo por instância, sem tabela externa, usa a cópia em
`Consolidated/` da seção 3.2.

**A diferença entre os dois conjuntos** está em uma propriedade só, e ela foi conferida
arquivo por arquivo:

- *Same Toolset*: as duas operações de um job reentrante **usam o mesmo `ToolSet`**. O
  carregador funde as duas em uma operação única de duração `p0 + p1`.
- *Different Toolset*: as duas **nunca** usam o mesmo, e de fato cada operação tem um id
  de toolset exclusivo (42/42 instâncias: nº de toolsets distintos = nº de operações). A
  operação 1 continua sendo uma operação separada, com o tempo dela.

É por isso que o solver precisa saber em qual modo está: `--DIFERENT_TOOLSETS_MODE 1` para
*Different*, `0` (o padrão) para *Same* e para as reconstruídas. **Rodar no modo errado
não dá erro** — produz um resultado silenciosamente errado.

### 3.2 `BaseInstances` e `Consolidated` — `.ssp` de arquivo único

Um arquivo por instância, autossuficiente: sem `.dat`, sem tabela de ferramentas. O
desenho segue o `.PMTC` da seção 3.3 — escalares numa linha, um vetor por linha, e uma
**matriz 0/1 densa de ferramenta × operação**. O que o IPMTC não tem campo para —
prioridade, par reentrante, horizonte e turno não supervisionado — entra como vetor ou
escalar extra.

`Consolidated/SameToolSets/n=75,p=0.24,r=0.5,t=650,v0.ssp`:

```
n=75,p=0.24,r=0.5,t=650,v0   <- 1  nome da instância (igual ao nome do arquivo)
2 75 650 80 2 720            <- 2  máquinas, operações, ferramentas, capacidade, dias, não-supervisionado
                             <- 3  em branco
147 66 98 …                  <- 4  tempo de processamento de cada operação
1 1 1 …                      <- 5  prioridade de cada operação (0 ou 1)
0 0 1 …                      <- 6  job de cada operação
0 1 0 …                      <- 7  índice da operação dentro do job (0, ou 1 na reentrância)
89 89 3238 …                 <- 8  id do conjunto de ferramentas de cada operação
15 16 17 34 …                <- 9  id REAL da ferramenta de cada linha da matriz
                             <- 10 em branco
1 1 0 0 …                    <- 11+ a matriz: uma linha por ferramenta, uma coluna por operação
0 0 1 0 …
```

As linhas 4 a 8 têm uma coluna por operação, na mesma ordem; a linha 9 tem uma por
ferramenta, na ordem das linhas da matriz. `dias` vira horizonte em minutos
(`dias × 1440`), e `não-supervisionado` é o minuto do dia em que o turno sem operador
começa.

Duas linhas merecem explicação, porque são o que o `.PMTC` não precisa ter:

- **linha 9, o id real de cada ferramenta.** No `.PMTC` a ferramenta *é* o índice da
  linha. Aqui o relatório do solver imprime o magazine em ids **reais**
  (`writeJobDetails` em `src/evaluateUteis.cpp`), e é por eles que se chega de volta ao
  código `TA…` original pelo `Processed/ToolMap/`. As linhas vêm na ordem de **primeira
  aparição**, varrendo as operações: é a mesma ordem que o carregador usa ao normalizar,
  então o índice da linha e o índice normalizado coincidem.
- **linha 8, o id do conjunto.** A matriz diz *quais* ferramentas cada operação exige, mas
  não diz que duas operações exigem o **mesmo** conjunto — e o solver usa isso: o
  *practitioner* agrupa as tarefas em famílias por id de conjunto
  (`src/practitioner.cpp`). No `Consolidated` o id é o da `ToolSetInt.csv`; nas
  reconstruídas cada operação tem o seu.

As três pastas de `BaseInstances` são três casos-base, que diferem no nº de máquinas e no
pool de jobs: `2M1` (2 máquinas, 11 instâncias), `6M1` (6 máquinas, 13), `6M2` (6
máquinas, 13). Todas com capacidade 80, 7 dias e turno não supervisionado às 720. Como no
*Same Toolset*, as duas operações de um job reentrante compartilham as ferramentas — rode
com `--DIFERENT_TOOLSETS_MODE 0`.

`Consolidated/` é reconstruído por conversão dos `.csv` da seção 3.1, não gerado de novo:

```bash
python3 scripts/instances/convertInstances.py --saida input     # reconstrói a pasta
python3 scripts/instances/convertInstances.py --conferir        # prova de fidelidade
```

O `--conferir` relê cada arquivo gerado e compara campo a campo com a origem, e compara
com o que já está em disco: **84 de 84 batem byte a byte**. Converter, e não gerar, é o
que garante que continuam sendo as instâncias dos resultados publicados —
`generateInstances.py same|different` sorteia um conjunto novo a cada execução, e por isso
se recusa a escrever por cima destas. O mesmo trabalho roda solto, sem depender do resto
do repositório, e é esse script que viaja junto com as instâncias.

O custo do formato é espaço: a matriz é quase toda zero, e as 121 instâncias ocupam
**312 MB** em disco (poucos MB compactadas, porque comprimem muito bem). O que se ganha é
um arquivo por instância e **um só carregador** — `SSP::loadInstanceSSP`, em
`src/loadData.cpp`, no lugar dos dois que liam os dois formatos antigos.

### 3.3 `BeezaoRaw` — `.PMTC`

Formato original do *benchmark* IPMTC, de Beezão et al., como republicado por Dang et al.

```
3 50 30 10        <- máquinas, jobs, ferramentas, capacidade do magazine
48                <- tempo de troca de ferramenta
15 15 6 32 ...    <- tempo de processamento de cada job (50 números)
0 0 0 0 0 ...     <- matriz ferramentas × jobs, 0/1, uma linha por ferramenta
```

Aqui **cada job tem uma operação só**, não há prioridade (o carregador marca todas como
prioritárias), não há reentrância e não há horizonte no arquivo — os experimentos deste
repositório reconstroem o horizonte a partir dos resultados suplementares do ALNS de
Beezão. O nome do arquivo codifica `m` (máquinas), `n` (jobs), `l` (ferramentas),
`c` (capacidade) e `s` (variante de tempo de troca, 0/1/2).

---

## 4. O que o nome do arquivo diz — e o quanto dá para confiar

`n=1000,p=0.25,r=0.6,t=3950,v18.csv`

| campo | intenção | confiável? |
|---|---|---|
| `n` | nº de **operações** (não de jobs) | **sim** — bate em 121/121 instâncias |
| `p` | fração de operações prioritárias | quase — exato em 67 de 84 (`MyInstances*`); desvio sempre pequeno |
| `r` | fração de **jobs** reentrantes | **não** — alvo de geração, não medida. Veja abaixo. |
| `t` | nº de ferramentas distintas | **sim** — confere em 121/121 |
| `v` | número de versão/variante; não descreve o conteúdo | — |

Sobre `r` e `t`, que são os dois que enganam:

- **`r`** é o alvo que o gerador recebeu, e o arredondamento afasta o valor do alvo nas
  instâncias pequenas: `n=5,r=0.5` tem 3 jobs, 2 reentrantes, logo 0,667. Nas
  reconstruídas o desvio é sempre **para cima** (+0,001 a +0,267) e encolhe com o tamanho.
  No *Different Toolset* o desvio chega a **−0,346**, porque o nome foi herdado da
  instância *Same* correspondente: os dois conjuntos casam pelo nome (as 42 chaves
  `(n,p,r)` são as mesmas), mas a estrutura de jobs não é a mesma — na `n=1000,r=0.6`, a
  *Same* tem 625 jobs e 375 reentrantes (0,600) e a *Different* tem 688 jobs e 312
  reentrantes (0,453).
- **`t`** no *Different Toolset* não tem relação com o conteúdo: a instância
  `t=1265` tem 5.075 ferramentas distintas. E nove instâncias de cada um dos dois
  conjuntos trazem `t=0` no nome, que é só um lugar vazio.

**Em resumo: se precisar de `n`, leia do nome; se precisar de `p`, `r` ou `t`, conte no
arquivo.** O validador da seção 6 imprime os valores medidos.

---

## 5. Como carregar e rodar

### 5.1 Pelo solver do repositório

```bash
make normalCompile       # compila em src/out/mainCpp
./src/out/mainCpp <arquivoJobs> <arquivoToolsets> <arquivoSaída> [opções]
```

| conjunto | arquivo de toolsets | modo |
|---|---|---|
| *Same Toolset* (`.csv`) | `./input/Processed/ToolSetInt.csv` | `--DIFERENT_TOOLSETS_MODE 0` |
| *Different Toolset* (`.csv`) | `./input/Processed/ToolSetInt.csv` | `--DIFERENT_TOOLSETS_MODE 1` |
| `Consolidated/SameToolSets` | `""` (string vazia) | `--DIFERENT_TOOLSETS_MODE 0` |
| `Consolidated/DiferentToolSets` | `""` (string vazia) | `--DIFERENT_TOOLSETS_MODE 1` |
| Reconstruídas | `""` (string vazia) | `--DIFERENT_TOOLSETS_MODE 0` |
| IPMTC | `""` (string vazia) | `--DIFERENT_TOOLSETS_MODE 0` |

Só o `.csv` precisa do segundo argumento; nos `.ssp` e `.PMTC` ele é ignorado e só vai
para o cabeçalho do relatório.

```bash
./src/out/mainCpp "./input/MyInstancesSameToolSets/n=75,p=0.24,r=0.5,t=650,v0.csv" \
                  ./input/Processed/ToolSetInt.csv ./saida.txt \
                  --METHOD pt --DIFERENT_TOOLSETS_MODE 0
```

`--METHOD` aceita `pt` (*parallel tempering*), `ga` (o AG de Dang et al.), `practitioner`
(heurística do profissional), `modelo` (PLIM, exige Gurobi) e `onb`. `--HELP` lista o
resto. Para rodar conjuntos inteiros, `scripts/experiments/runExperiment.sh` já traz os
parâmetros calibrados de cada conjunto.

> **Os dois formatos de arquivo único são escolhidos pela extensão** — `.ssp` ou `.PMTC`
> (`src/SSP.cpp`); qualquer outra extensão cai no leitor do `.csv` legado, que exige o
> `.dat` irmão e a tabela de ferramentas. Antes da unificação a escolha era por
> **substring do caminho** (`BaseInstances`, `Consolidated`), e mover ou renomear uma
> pasta fazia cair no carregador errado em silêncio.

### 5.2 Lendo por conta própria

Leitor mínimo, só com a biblioteca padrão:

```python
from pathlib import Path

def carrega(caminho):
    linhas = Path(caminho).read_text().splitlines()
    nome = linhas[0]
    maquinas, n_ops, n_ferr, capacidade, dias, nao_supervisionado = map(int, linhas[1].split())
    tempos      = [int(x) for x in linhas[3].split()]
    prioridades = [int(x) for x in linhas[4].split()]
    jobs        = [int(x) for x in linhas[5].split()]
    indices     = [int(x) for x in linhas[6].split()]
    conjuntos   = [int(x) for x in linhas[7].split()]
    ferramentas = [int(x) for x in linhas[8].split()]

    exigidas = [[] for _ in range(n_ops)]
    for linha, ferramenta in zip(linhas[10:10 + n_ferr], ferramentas):
        for i, bit in enumerate(linha.split()):
            if bit == "1":
                exigidas[i].append(ferramenta)

    operacoes = [{"job": jobs[i], "operacao": indices[i], "tempo": tempos[i],
                  "prioridade": prioridades[i], "conjunto": conjuntos[i],
                  "ferramentas": exigidas[i]} for i in range(n_ops)]
    return {"nome": nome, "capacidade": capacidade, "maquinas": maquinas, "dias": dias,
            "nao_supervisionado": nao_supervisionado}, operacoes
```

Dentro do repositório, `scripts/ssp/instances.py` já faz isso para os três formatos e
devolve a mesma estrutura, inclusive para os caminhos `.txt` que os relatórios em
`output-final/` ainda citam:

```python
import sys; sys.path.insert(0, "scripts")
from ssp.instances import load_instance
inst = load_instance("input/MyInstancesSameToolSets/n=75,p=0.24,r=0.5,t=650,v0.csv")
print(inst.capacity, inst.machines, inst.n_ops, inst.n_priority, inst.reentrant_jobs())
```

---

## 6. Validação

Reproduza com:

```bash
python3 scripts/instances/validateInstances.py            # resumo
python3 scripts/instances/validateInstances.py --detalhe  # todos os problemas
python3 scripts/instances/validateInstances.py --csv indicadores.csv
```

O script confere, nas 121 instâncias dos três conjuntos: formato e tipos de cada campo,
operação 1 sem operação 0, operação repetida, job com mais de duas operações, prioridade
e operação fora do domínio, tempo não positivo, operação sem ferramentas, toolset ausente
da tabela (`.csv`) ou cabeçalho e matriz truncados (`.ssp`), conjunto maior que o *magazine*, operação mais longa que o horizonte inteiro, a
propriedade que define o conjunto (*Same* compartilha o toolset entre as duas operações de
um job reentrante, *Different* nunca compartilha), id de job além do número de operações
(estoura a matriz ferramenta × job do carregador), conteúdo duplicado entre arquivos e a
correspondência entre `n`, `p`, `r`, `t` e o conteúdo.

**Resultado: nenhum defeito e nenhum aviso nas 121 instâncias.** O que sobra são 65
divergências entre o nome do arquivo e o conteúdo — a seção 4 — reportadas numa categoria
à parte, `NOME`:

| campo | casos | natureza |
|---|---|---|
| `r` | 53 | misto. Nas reconstruídas o desvio é pequeno e sempre para cima (+0,001 a +0,267): é o arredondamento para um número inteiro de jobs, e aí o nome vale como alvo declarado. No *Different Toolset* o nome foi herdado da instância *Same* de mesmo tamanho e descreve outra estrutura (0,453 contra 0,6) — **errado**. |
| `p` | 12 | **alvo**. São os níveis 0,25 / 0,50 / 0,75 do desenho fatorial, que as tabelas do capítulo de resultados usam para agrupar as instâncias em trios. O valor atingido difere por arredondamento. |

Essas duas não são corrigíveis por renomeação, porque **`n`, `p` e `r` do nome são a
chave de linha de todo o pipeline de resultados** — `instance_key`, em
`scripts/ssp/results.py`, lê a tupla `(n, p, r)` do nome do arquivo de relatório, e é ela
que identifica cada linha das tabelas do capítulo de resultados. Mudar `p` desmancharia,
ainda por cima, o agrupamento em trios.

Renomear também exige cuidado com os resultados já produzidos: **cada um dos 2.646
relatórios em `output-final/` grava o caminho da sua instância na primeira linha**, e a
validação de resultado (`scripts/results/validateRuns.py`) carrega a instância por ali.

O validador imprime, por conjunto, quantas instâncias conferem em cada campo, e o
`--csv` traz `p_medido`, `r_medido` e uma coluna `nome_*` por campo. Com `--detalhe`,
lista as 65 uma a uma.

### O que está correto

Vale registrar o que foi conferido e passou, porque é o que sustenta o uso dos conjuntos:

- **A propriedade que define cada conjunto se sustenta em todas as instâncias**: no *Same*,
  as duas operações de todo job reentrante compartilham o toolset; no *Different*, nenhuma
  compartilha, e cada operação tem um toolset exclusivo.
- **Nenhum toolset referenciado está ausente** de `ToolSetInt.csv`, nos 84 arquivos
  `.csv`; e nos 37 `.ssp` a estrutura fecha — o cabeçalho declara o mesmo número de
  operações que cada vetor traz e o mesmo número de ferramentas que a matriz tem linhas.
- **Nenhuma operação sem ferramentas**, apesar de a tabela ter conjuntos vazios.
- **Nenhum job com mais de duas operações**, nenhuma operação 1 órfã, nenhuma operação
  repetida, nenhum tempo não positivo, nenhuma prioridade fora de `{0,1}`.
- **Nenhum conteúdo duplicado**: as 121 instâncias são distintas entre si.
- **`n` bate em 121/121.**
- **Nenhuma operação exige mais ferramentas do que o *magazine* comporta.** Vale
  conferir isso ao gerar instâncias novas: **33 dos 3.464 conjuntos da tabela passam de
  80** (o maior tem 184), e `scripts/instances/filterCandidates.py` é quem os lista.
- `ToolSetInt.csv` tem 3.464 toolsets, ids de 1 a 3.464, sem repetição e sem buracos,
  e os tamanhos batem com a planilha original (`TL52` → 105 ferramentas nos dois).

### Estrutura dos conjuntos de ferramentas

Dois conjuntos idênticos, ou um contido no outro, são atendidos por **uma mesma carga do
*magazine***: onde isso é comum, a instância favorece o agrupamento e exige menos trocas.
É a diferença estrutural mais forte entre os três conjuntos, e o validador a mede:

| conjunto | operações | conjuntos distintos | operações que repetem um conjunto | conjuntos contidos em outro |
|---|---|---|---|---|
| Reconstruídas | 6.632 | 1.558 | **5.074 (77%)** | 216 (13,9% dos distintos) |
| *Same Toolset* | 20.121 | 12.888 | 7.233 (36%) | 174 (1,4%) |
| *Different Toolset* | 20.121 | 20.051 | 70 (0,3%) | 303 (1,5%) |

As reconstruídas repetem muito: `n=376,r=0.5` tem 376 operações e só **50** conjuntos
distintos. É o que a dissertação chama de "ferramentas favoráveis ao agrupamento" — e,
somado à ocupação mediana de 10%, explica por que ali o que decide o resultado são as
trocas, e não o que cabe no horizonte.

No *Same Toolset* a repetição é exatamente a reentrância: em `n=75`, 75 operações, 50
jobs, 25 reentrantes e **25** repetições. Ou seja, fora o par reentrante, dois jobs
distintos nunca compartilham conjunto. No *Different Toolset* nem isso: 70 repetições em
20.121 operações.

Na tabela `ToolSetInt.csv` inteira, dos 3.464 conjuntos: 22 são vazios, 3.078 são
distintos (**364 ids repetem a lista de outro id**), 367 estão contidos em outro, e 2.711
são maximais. Os 22 vazios (`TL656`, `TL657`, `TL658`, `TL668`–`TL677`, `TL824`, `TL1100`,
`TL1278`, `TL2515`, `TL2684`, `TL2800`, `TL3006`, `TL3053`, `TL3110`) já vêm sem nenhum
código na planilha original de Dang et al., e **nenhum deles é referenciado** por um job
real (`Processed/{250,750,1000}.csv`) nem por uma operação das 121 instâncias: são linhas
da tabela de consulta, não dado de instância.

Um passo além disso, já fora do validador: `scripts/results/maximalClasses.py` reproduz as
**classes maximais** que o AG de Dang et al. monta — grupos de tarefas cuja *união* de
ferramentas cabe no *magazine*, isto é, blocos que rodam sem nenhuma troca. É onde a
diferença entre os dois conjuntos aparece com mais força: no *Same Toolset* nenhuma classe
estoura a capacidade, enquanto no *Different Toolset* a operação 1 traz em média 14
ferramentas que não estão na união da classe e **37 das 42 classes de `n=399` estouram**
os 80 lugares.

---

## 7. Os dados originais de Dang et al.

Baixados de <https://github.com/vinhise/pmstsup> (commit `24461b8`) e organizados em
`.external/dang-organizado/` — pasta ignorada pelo git, com `MANIFEST.sha256` para
conferência. Veja `.external/README.md`.

A comparação com as cópias deste repositório:

| arquivo | resultado |
|---|---|
| 1.440 instâncias IPMTC-II | **1.439 idênticas byte a byte**; a `instanceLarge932` difere em 1 byte — uma linha em branco a mais no original. Nenhum dado difere. |
| 1.440 instâncias IPMTC-I | idênticas byte a byte (o repositório original inclui ainda um `instance245_….PMTC~`, arquivo de *backup* de editor, cópia exata do `.PMTC`) |
| `Data Tool Set Compositions.xlsx` | **idêntico célula a célula** (3.464 conjuntos) |
| `Data Jobs.xlsx` | mesmas 2.000 linhas, **reordenadas**: a cópia local está ordenada por item/toolset e a original por id de job. Nenhum valor mudou — conferido como multiconjunto, aba por aba. |
| `Example 4_MIMU…`, `Pretest Crossover…` | idênticos |

Ou seja: os dados de origem deste trabalho são os publicados, sem alteração de conteúdo.

A cadeia de derivação dos conjuntos gerados é:

```
Data Tool Set Compositions.xlsx   (TL → lista de códigos TA)
        │
        ├── ToolMap/ToolSetMappingAll.json   (TA → inteiro, 9.277 ferramentas)
        │
        └── Processed/ToolSetInt.csv         (TL → lista de inteiros, 3.464 conjuntos)
                    │
Data Jobs.xlsx ─────┴──→ Processed/{250,750,1000}.csv ──→ instâncias geradas
  (3 abas: 2M376/250 jobs, 6M1201/750, 6M1401/1000)
```

As três abas de `Data Jobs.xlsx` correspondem aos três casos-base das reconstruídas
(`2M1`, `6M1`, `6M2`).

---

## 8. Para empacotar e enviar

O mínimo que torna os conjuntos utilizáveis:

```
input/MyInstancesSameToolSets/       84 arquivos (42 .csv + 42 .dat)
input/MyInstancesDiferentToolSets/   84 arquivos
input/BaseInstances/                 37 .ssp em três subpastas
input/Processed/ToolSetInt.csv       sem isto os dois primeiros não significam nada
input/README.md                      este arquivo
scripts/instances/validateInstances.py
```

As reconstruídas já vão no formato de arquivo único. Para os outros dois conjuntos, a
alternativa é mandar `input/Consolidated/` no lugar dos `.csv`: aí nada depende de tabela
externa, ao custo de 300 MB em disco (poucos MB compactados) em vez de 1,2 MB. Vão juntos
`scripts/instances/convertInstances.py`, que documenta o `.ssp`, e `validateInstances.py`.

Se for enviar também os originais de terceiros, `.external/dang-organizado/` já está
pronto, com manifesto. Os `.PMTC` do IPMTC e as planilhas são de Dang et al. / Beezão et
al. — redistribua citando a fonte.

Os geradores estão em `scripts/instances/generateInstances.py` (`same`, `different`,
`base`), caso a outra pessoa queira produzir instâncias novas em vez de usar estas.
