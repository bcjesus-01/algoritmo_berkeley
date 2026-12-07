# Algoritmo de Berkeley com MPI

Sincronização de relógios em um sistema distribuído usando o **algoritmo de Berkeley**, implementado em **C com MPI** para qualquer número de processos.

Trabalho da disciplina de Sistemas Distribuídos (Ciência da Computação, UESC).

## O algoritmo

O algoritmo de Berkeley (Gusella e Zatti, 1989) sincroniza relógios **sem uma fonte de hora externa**. Um nó mestre consulta os demais, calcula a **média das diferenças** e envia a cada nó o **ajuste** que ele deve aplicar. No final, todos os nós, inclusive o mestre, passam a marcar a mesma hora.

## Como o código funciona

| Etapa | O que acontece | Chamada MPI |
|---|---|---|
| 1 | Cada processo lê a sua hora inicial (`HH:MM:SS`) dos argumentos | — |
| 2 | O mestre (**rank 0**) envia a sua hora a todos | `MPI_Bcast` |
| 3 | Cada nó calcula a diferença para o mestre, e o mestre coleta todas | `MPI_Gather` |
| 4 | O mestre calcula a média e o ajuste de cada nó (`média − diferença`) | — |
| 5 | O mestre envia os ajustes, e cada nó corrige o próprio relógio | `MPI_Scatter` |
| 6 | O mestre coleta os valores de antes e depois e imprime a tabela | `MPI_Gather` |

## Requisitos

- Compilador C
- Open MPI (ou MPICH)

```bash
sudo apt install openmpi-bin libopenmpi-dev
```

## Compilar e executar

```bash
mpicc berkeley.c -o berkeley
mpirun -np 4 ./berkeley 17:50:00 18:00:00 17:20:00 18:40:00
```

Passe uma hora por processo, na ordem dos ranks. O primeiro valor é a hora do mestre. Se faltar alguma hora, o nó usa a hora local com um desvio aleatório e mostra um aviso.

Saída:

```
Berkeley com MPI | 4 processo(s) | média das diferenças: +450.000 s
Nó |    Antes     | Diferença (s) | Ajuste (s) |    Depois
 0 | 17:50:00.000 |       +0.000  |   +450.000 | 17:57:30.000
 1 | 18:00:00.000 |     +600.000  |   -150.000 | 17:57:30.000
 2 | 17:20:00.000 |    -1800.000  |  +2250.000 | 17:57:30.000
 3 | 18:40:00.000 |    +3000.000  |  -2550.000 | 17:57:30.000
```

A média é (0 + 600 − 1800 + 3000) / 4 = +450 s, então todos os nós convergem para 17:50:00 + 7 min 30 s = **17:57:30**.

### Descarte de outliers (opcional)

Por padrão, a média usa todas as diferenças. Para ignorar relógios muito discrepantes, defina `LIMITE`, em segundos:

```bash
LIMITE=2000 mpirun -np 4 ./berkeley 17:50:00 18:00:00 17:20:00 18:40:00
```

Nesse exemplo, o nó 3 (+3000 s) fica fora da média, mas também recebe o ajuste. Todos convergem para 17:43:20.

## Simplificações

- **Relógios simulados:** como todos os processos rodam na mesma máquina, as horas vêm dos argumentos em vez do relógio do sistema.
- **Atraso de rede ignorado:** o algoritmo original compensa o tempo de ida e volta (RTT) das mensagens; aqui ele é desprezível.
- **Uma única rodada:** em um sistema real, a sincronização se repete periodicamente.
- **Ajuste instantâneo:** sistemas reais corrigem o relógio aos poucos para o tempo nunca "voltar".

## Documentação

O arquivo [PASSO_A_PASSO.md](PASSO_A_PASSO.md) explica cada etapa do desenvolvimento, as decisões tomadas e como remontar o projeto do zero.

## Estrutura

```
berkeley.c          código-fonte comentado
PASSO_A_PASSO.md    explicação detalhada do desenvolvimento
exemplo_saida.txt   saída do exemplo acima
```
