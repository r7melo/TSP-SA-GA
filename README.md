> Todos os comandos são para windows via cmd

## Instalar o Compilador

windows
```
winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT
gcc --version
```

linux
```
sudo apt update
sudo apt install build-essential
gcc --version
```

## Instalar o gerenciador de projeto

windows
```
winget install -e --id ezwinports.make
make --version
```

linux
```
sudo apt update
sudo apt install build-essential
make --version
```

## Compilacao

Compilar ambos:
```
make
```

Compilar apenas o Simulated Annealing:
```
make sa
```

Compilar apenas o Genetic Algorithm:
```
make ga
```

Compilar apenas o Genetic Algorithm Parallel:
```
make sa-omp
```

Compilar apenas o Genetic Algorithm Parallel:
```
make ga-omp
```

## Execucao

Simulated Annealing
```
make sa-run IN=131
```

Genetic Algorithm
```
make ga-run IN=131 M=ox
```

Simulated Annealing Parallel
```
make sa-omp-run IN=131
```

Genetic Algorithm Parallel
```
make ga-omp-run IN=131 M=ox
```

- O valor **131** é referente a instância `131.tsp` da pasta `in`, logo pode ser alterado para qualquer outra instância.
- O parâmetro **M** define o método de crossover do GA: `ox`, `cx`, `pmx` ou `gnx`. Sem esse parâmetro, ele não utiliza o cruzamento.
## Formato dos dados

As entradas seguem o formato TSPLIB simplificado com coordenadas 2D:

```text
NAME: exemplo
TYPE: TSP
DIMENSION: 3
EDGE_WEIGHT_TYPE: EUC_2D
NODE_COORD_SECTION
1 10 10
2 20 10
3 15 20
EOF
```

A saida segue o formato `.tour`, contendo nome, comentarios, dimensao, peso total estimado e a secao `TOUR_SECTION`, sem mensagens extras no arquivo:

```text
NAME: exemplo
COMMENT:  Simulated Annealing
TYPE: TOUR
DIMENSION: 3
TOTAL_WEIGHT: 34
TOUR_SECTION
1
2
3
EOF
```
