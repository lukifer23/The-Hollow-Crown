# How fast it runs

**Historical measurements through 1.04.** [Current performance](PERFORMANCE.md) · [Release evidence](VALIDATION.md) · [Raw recordings](../benchmarks) · [Front page](../README.md#on-the-handheld)

Real Tekko One handhelds, 480×360 world and 640×480 output, playing recorded journeys. Newest first. The screen can show 55 frames a second.

## 1.04 on the original Tekko

Harder places than before: after the ending, with nine or ten people in view and a speech bubble over most of them.

| Where | 1.03 | 1.04 | Late frames, 1.03 | Late frames, 1.04 |
|---|---:|---:|---:|---:|
| Brindlewick, in the crowd by the bell | 44.9 | 44.1 | 22.9% | 25.4% |
| Brindlewick, in the lane | 43.8 | 43.7 | 26.5% | 26.4% |
| Bellbough, beside the chair | 55.1 | 55.0 | 0.2% | 0.3% |

[What was run](archive/validation/20-094.md#physical-104)

## 1.03 on both Tekkos

The same slow walk in the same places, eleven seconds each. 1.02 and 1.03 are the original Tekko.

| Where | 1.02 | 1.03 | Late frames, 1.02 | Late frames, 1.03 | 1.03 on the second Tekko |
|---|---:|---:|---:|---:|---:|
| Brindlewick, by the bell | 44.2 | 50.6 | 25.0% | 9.1% | 50.6 |
| Bellbough | 50.8 | 53.8 | 8.4% | 2.5% | 53.8 |
| Windmere | 54.5 | 55.1 | 1.3% | 0.2% | 55.1 |
| Blackroot | 54.3 | 55.0 | 1.5% | 0.2% | |
| The Drowned March | 55.0 | 55.1 | 0.3% | 0.2% | |

A frame is late here if it took more than 20 ms. Memory stayed under 50 MB. [What was run](archive/validation/21-103.md#physical-103) and [where the time went](archive/architecture/budget.md#where-a-frame-goes)

## 1.01 on the second Tekko

The same slow walk in the same five places, once with 1.0 and once with 1.01, eleven seconds each.

| Where | 1.0 | 1.01 | Late frames, 1.0 | Late frames, 1.01 |
|---|---:|---:|---:|---:|
| Windmere | 47.2 | 54.8 | 17.0% | 0.9% |
| Blackroot | 50.4 | 54.3 | 9.4% | 1.5% |
| Bellbough | 49.1 | 51.2 | 12.3% | 7.7% |
| The Drowned March | 54.9 | 55.1 | 0.3% | 0.0% |
| Hearthvale | 44.5 | 44.7 | 24.5% | 23.7% |

A frame is late here if it took more than 20 ms. Memory stayed under 50 MiB. [What was run](archive/validation/21-103.md#physical-101)

## Earlier versions

On the [original Tekko with 0.88](archive/validation/18-086.md#physical-088), the opening of [Long Road](../benchmarks/tekko/0.88-longroad-480.csv.gz) averaged **52.6 FPS**, up from 48.1 in 0.87, and [Briar Edge with its fights](../benchmarks/tekko/0.88-briar-480.csv.gz) **49.2 FPS**, up from 44.1. The middle of Brindlewick is the slowest ordinary place at 36.8, up from 33.1. Indoor rooms hold 55. These are short recorded routes, not a long evening of play.

On the [original Tekko with 0.85](archive/validation/17-082.md#physical-085), a 27-second [walk through King's Rest and into the armory](../benchmarks/tekko/0.85-kingsrest-480.csv.gz) averaged **55.14 FPS** in play. The slowest frame in play took 20.0 ms. Peak process memory was 45.0 MiB.

On the [original Tekko with 0.84](archive/validation/17-082.md#physical-084), a 29-second [trip round the Glass Coast and into the looking rooms](../benchmarks/tekko/0.84-glasscoast-480.csv.gz) averaged **55.12 FPS** in play. The slowest frame in play took 24.6 ms. Peak process memory was 45.2 MiB.

On the [original Tekko with 0.83](archive/validation/17-082.md#physical-083), a 40-second [visit to Hushwater, the Pillow and the Big Dim](../benchmarks/tekko/0.83-underdeep-480.csv.gz) averaged **55.13 FPS** in play. The slowest frame in play took 25.5 ms. Peak process memory was 45.0 MiB.

On the [original Tekko with 0.82](archive/validation/17-082.md#physical-082), a 42-second [visit to Emberfall, the splinter and the Colossus](../benchmarks/tekko/0.82-emberfall-480.csv.gz) averaged **55.06 FPS** in play. The slowest frame in play took 36 ms. Peak process memory was 44.6 MiB.

On the [original Tekko with 0.81](archive/validation/16-078.md#physical-081), a 37-second [evening at the inn and down its cellar](../benchmarks/tekko/0.81-roadhouse-480.csv.gz) averaged **53.76 FPS**. The slowest frame in play took 37 ms. Peak process memory was 44.1 MiB. On the same older route, 0.80 and 0.81 both averaged 51 FPS.

On the [original Tekko with 0.80](archive/validation/16-078.md#physical-080), a 70-second [run from the Briar King to the camp](../benchmarks/tekko/0.80-thorncourt-480.csv.gz) averaged **55.13 FPS**. The slowest frame in play took 26 ms. Peak process memory was 43.5 MiB. On the same older route, 0.79 and 0.80 both averaged 51 FPS.

On the [original Tekko with 0.79](archive/validation/16-078.md#physical-079), a 40-second [fight with everything in Briar Edge](../benchmarks/tekko/0.79-briar-480.csv.gz) averaged **55.10 FPS**. The slowest frame took 29 ms. Peak process memory was 43.7 MiB. On the same older route, 0.78 and 0.79 both averaged 51 FPS.

On the [original Tekko with 0.78](archive/validation/16-078.md#physical-078), a 40-second [run through the choir and the whole Low Crypt](../benchmarks/tekko/0.78-crypt-480.csv.gz) averaged **55.13 FPS** in play, Undertow included. No frame took 25 ms. Peak process memory was 43.6 MiB. On the same older route, 0.77 and 0.78 both averaged 51 FPS.

On the [original Tekko with 0.77](archive/validation/15-074.md#physical-077), the [lamp road story](../benchmarks/tekko/0.77-footprints-480.csv.gz) averaged **47.50 FPS** in play and the [wardens' jobs](../benchmarks/tekko/0.77-wardens-480.csv.gz) **45.61**. Peak process memory was 45.0 MiB. On the identical March route, 0.76 and 0.77 averaged 53.25 and 53.21 FPS in the Drowned March.

On the [original Tekko with 0.76](archive/validation/15-074.md#physical-076), the [Drowned March](../benchmarks/tekko/0.76-march-480.csv.gz) averaged **53.25 FPS** in play. The whole journey from Bellbough and back averaged **44.28**. Peak process memory was 44.3 MiB. On the same older route, 0.75 and 0.76 both averaged 51 FPS.

On the [original Tekko with 0.75](archive/validation/15-074.md#physical-075), the [road to Owlhold](../benchmarks/tekko/0.75-owlhold-480.csv.gz) averaged **46.44 FPS** in play and **55.10** inside the fort. Peak process memory was 43.5 MiB. On the same older route, 0.74 and 0.75 both averaged 51 FPS.

On the [original Tekko with 0.74](archive/validation/15-074.md#physical-074), a new traveler did four [peaceful jobs](../benchmarks/tekko/0.74-bounties-480.csv.gz) around the village and the farm at **40.65 FPS** in play and stayed below 43 MiB peak process memory. On the same older route, 0.73 and 0.74 both averaged 51 FPS.

On the [original Tekko with 0.73](archive/validation/14-071.md#physical-073), two fresh travelers reached Bellbough in different ways. The [bell board route](../benchmarks/tekko/0.73-knock-480.csv.gz) averaged **44.94 FPS** in play. [Joss’s route](../benchmarks/tekko/0.73-tideletter-480.csv.gz) averaged **48.20 FPS**. Both ran at 480×360 with a 640×480 interface, verified the reply and reward after reload and stayed below 44 MiB peak process memory. Each route had one gameplay frame over 50 ms.

On the [original Tekko with 0.72](archive/validation/14-071.md#physical-072), a traveler went from Brindlewick through the Watch, freed Vesper, made a pocket sky and returned home. Gameplay averaged **54.26 FPS** across that trip, including **55.08 in the six Vault chambers**. Peak process memory was 43.8 MiB. Five transition frames took at least 50 ms. [Full trace](../benchmarks/tekko/0.72-nightprint-480.csv.gz)

On the [original Tekko with 0.71](archive/validation/14-071.md#physical-071) the White Stag journey averaged 46.2 FPS in play, including 50.1 in Blackroot. On the same field guide route as 0.71a, the longest book illustration upload dropped from 19.22 to 4.63 ms. Some transitions still reach 51 ms.

On the [original Tekko with 0.71a](archive/validation/13-069.md#physical-071a), the Amber Caravan trading journey averaged 46.6 FPS in play and the naturalist’s journey averaged 39.8 FPS. Both reached 36.3 ms or less at the 95th percentile at 480×360. The second run read the bestiary on the installed game with a disposable traveler. Rapid page changes and the longest saves still cost a frame.

On the [original Tekko with 0.69](archive/validation/13-069.md#physical-069), a fresh traveler reached the Vault, opened all three locks on Vesper and brought the mantle back to the court. At 480×360 the 9,019 gameplay frames took 18.14 ms median, 18.94 ms p95 and 36.17 ms p99. Peak process memory was 44,144 KiB. This was an automated run on the handheld with a separate save.

On the [third Tekko running 0.68](archive/validation/12-067.md#physical-068), the road-sign trip and Tor’s window both saved and reloaded on the card. Their median gameplay frame times at 480×360 were 18.25 and 18.30 ms, with p95 of 36.24 and 36.29 ms. Peak process memory was 43.1 MiB.

On the [original Tekko running 0.67](archive/validation/12-067.md#physical-067), a fresh traveler walked to the court, used all four rooms and returned. Of 5,154 frames, 4,782 were gameplay. Those took 18.14 ms median, 19.02 ms p95 and 36.22 ms p99. The first frame took 3.09 seconds. Peak process memory was 42.6 MiB. The farm and forest still have more 36 ms frames. See the [lamp comparison](guide/fieldbook.md#tors-window) from the same unit.

The [original Tekko running 0.66](archive/validation/11-063.md#physical-066) reached the first frame of the rescue in 3.22 seconds. At 480×360, walking and riding gameplay took 18.15 ms median and 36.10 ms p95. The flight up to the fort averaged 55.13 fps and the way down 49.83. The installed build then averaged 49.87 fps on the 20,066-frame walk across the courtyard, back out through the low gate and on to Saltwake. Peak process memory was 42.1 MiB.

The [earlier 0.63 run on the third Tekko](archive/validation/11-063.md#physical-063) averaged 46.58 fps through the first adventure and 43.67 fps through the chimes quest at 480×360. Both reached the first frame in under 3.3 seconds. The slowest gameplay frame took 69 ms, including 62 ms for a save. Peak process memory was 43.1 MiB.

On the [original Tekko at 480×360](archive/validation/10-059.md#physical-061) the 0.61 village run took 18.29 ms median and 36.34 ms p95 per gameplay frame. Sparring took 18.16 ms and 36.19 ms. Both controller replays verified progress after reloading from the card. Peak process memory was 40.8 MiB. The [0.60 results](archive/validation/10-059.md#physical-060) include the kettle crab trip and riding.

## Short walks on the early builds

| Where | Average FPS | Measured with |
|---|---:|---|
| Windmere | 55.1 | [1.03](archive/validation/21-103.md#physical-103) |
| The Drowned March | 55.1 | [1.03](archive/validation/21-103.md#physical-103) |
| Blackroot | 55.0 | [1.03](archive/validation/21-103.md#physical-103) |
| Bellbough | 53.8 | [1.03](archive/validation/21-103.md#physical-103) |
| Brindlewick, turning right round beside the bell | 50.6 | [1.03](archive/validation/21-103.md#physical-103) |
| Brindlewick, in a crowd of nine or ten | 44.1 | [1.04](archive/validation/20-094.md#physical-104) |
| Emberfall, Hushwater, the Glass Coast and Briar Edge | 55.1 | [0.92](archive/validation/19-089.md#physical-092) |
| King's Rest and the long hall | 55.0 and 55.1 | [0.91](archive/validation/19-089.md#physical-091) |

Those short walks measured the busy parts of Brindlewick at the time. See [current timings and longer routes](PERFORMANCE.md) and [earlier measurements](SPEED.md).
