# ghighway

Autopista nocturna ASCII en **C puro** con **TrueColor (24-bit)** y paleta **Gruvbox Material** (`#282828`), sin dependencias externas ni flags.

![ghighway](assets/preview.png)

## Compilar e instalar

```bash
make
make install   # instala en ~/.local/bin/ghighway
```

## Uso

```bash
ghighway
```

Incluye 4 carriles (2 por sentido), prevención de colisiones, cielo nocturno con estrellas, luna, nubes, skyline iluminado, farolas, árboles y 9 tipos de vehículos: sedán, deportivo, pickup, furgoneta, autobús, camión tráiler, motocicleta, patrulla (sirena rojo/azul) y ambulancia.

## Controles en vivo

- `h`: destello de faros
- `Space` / `p`: pausar / reanudar
- `r`: regenerar tráfico
- `q` / `Esc` / `Ctrl+C`: salir
