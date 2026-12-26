# Sources and acknowledgments

The source labels in [designs.csv](designs.csv) and [lottery.csv](lottery.csv) describe the starting collections recorded in the project handoffs. They can apply to several successive modifications of the same design.

- **LJCR** — Daniel M. Gordon and contributors, [La Jolla Covering Repository](https://doi.org/10.5281/zenodo.24119701), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). See the [archive](https://github.com/dmgordo/LJCR) for the original constructions and contributor information.
- **JackYBT + LJCR** — Also draws on [JackYBT, improved-covering-designs](https://github.com/JackYBT/improved-covering-designs), [CC0](https://creativecommons.org/publicdomain/zero/1.0/). The project used the December 2026 collection.
- **built from nothing** — Found by symmetry search without a starting design, so there is no earlier construction to credit.
- **coset words** — Found by search without using anyone else's blocks. The idea of building designs this way comes from [Cairn Commons](https://cairn-commons.com) claims [C-141](https://cairn-commons.com/claims/C-141) by ben and [C-149](https://cairn-commons.com/claims/C-149), [C-151](https://cairn-commons.com/claims/C-151) and [C-152](https://cairn-commons.com/claims/C-152) by gabrielmartinezwp, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). C(24,12,7) <= 812 was published before ours, in [a paper by Adrián Castro Puertas](https://hexagonmath.org/abs/2612.02329v1) from December 15, 2026. Our search reached the same size on its own.
- **coset words + LJCR** — Joins our coset word designs with designs from LJCR.
- **coset words + 113121101 + LJCR** — Also draws on [113121101, covering-designs-2026](https://github.com/113121101/covering-designs-2026), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), which itself builds on Cairn Commons claims.
- **translate words** — A wider version of coset words, found by search without using anyone else's blocks. Each group of points can use any subset together with all its shifted copies, not only subspaces. The search program for these is not published here yet.

The project modified earlier designs through point insertion or deletion, products of smaller designs, local search, block merging and coverage repair. The round column identifies when the retained version was produced. Rounds 1, 3 and 5 were Claude-assisted and rounds 2 and 4 were ChatGPT-assisted. Round 6 was ChatGPT-assisted, and round 7 was Claude-assisted and built on ChatGPT's idea and some of its round 6 designs. Round 9 (Claude) removed single unneeded blocks from round 7 designs. Round 8 was a test and produced no designs here. Claude and ChatGPT worked on rounds 10 to 16 together: templates (10), coset words (11), designs built from round 11 (12 and 13) and translate words (14 to 16). Credit for the original constructions remains with their contributors.

[Covering Repository](https://coveringrepository.com/) was used for comparisons. The index does not track live standings or submission status.

This repository's own code is under the MIT license and its designs and data are under CC BY 4.0. See [LICENSE](LICENSE) and [LICENSE-DESIGNS.md](LICENSE-DESIGNS.md). Changes made to the LJCR designs are described above, as that license asks.
