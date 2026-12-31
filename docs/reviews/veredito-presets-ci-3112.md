# Veredito: revisão dos presets no CI (COMMUNITY-FILES)

Commit revisado: 0d28405ba1e29b747025e9fda10d49181bcca5bc

Veredito: APROVADO

Parecer do main sobre o diff de `.github/workflows/ci.yml` (commit `6bb1899d`, só configuração): os quatro presets configuram sem compilar na perna Linux compartilhada, no trabalho "Windows - compartilhado" e no `windows-compila`; o passo "Windows - estatico" foi retirado.

Ressalva: nenhum trabalho do CI volta a compilar os presets. A compilação dos quatro fica provada pela rodada 52978480105 sobre 8baf398f, verde.

Revisão do main (a revisão é do main desde 29/12). Este arquivo só grava o parecer dele.
