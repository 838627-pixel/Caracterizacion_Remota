# Caracterización del MAX5400 y del INA333 con Arduino

| Archivo | Qué es |
|---|---|
| `sketch_nov30a.ino` | Arduino: barrido del potenciómetro MAX5400 como resistencia variable (con R_REF = 21,9 kΩ). |
| `sketch_nov30b.ino` | Arduino: barrido de ganancia del INA333 con el MAX5400 como R_G. |
| `barrido.csv` | Datos del barrido del potenciómetro (resistencia de cada código). |
| `barrido1.csv` | Ganancia del INA333 con el generador a 0,28 Vpp (ganancias altas). |
| `barrido2.csv` | Ganancia del INA333 con el generador a 3 Vpp (ganancias bajas). |
| `perfil_MAX5400.ipynb` | Análisis del potenciómetro: perfil de resistencia, linealidad e histéresis. |
| `ganancia_INA333.ipynb` | Análisis del INA333: une los dos barridos y compara con G = 1 + 100 kΩ/R_G. |
| `ganancia_INA333.csv` | Ganancia final de cada código (generado por `ganancia_INA333.ipynb`). |
