# Auditoría de fuente externa — `/home/laviles/External_sources/codexion`

**Alcance (solo lectura):** `/home/laviles/External_sources/codexion`  
**Fecha de auditoría:** 2026-12-04  
**Objetivo:** inventariar el material, determinar si hay guía completa y si hay implementación completa, y separar este referente externo del diseño propio de Codexion (proyecto Codexion).

## 1) Inventario (evidencia)

### Archivos presentes
- Raíz: `CODEXION_MASTER_GUIDE.md`, `codexion.pdf`, `en.subject.pdf`
- Guías EN: `guides/en/01_understanding_and_setup.md` ... `guides/en/10_readme_and_defense.md` (10 archivos)
- Guías ES: `guides/es/01_understanding_and_setup.md` ... `guides/es/10_readme_and_defense.md` (10 archivos)
- Tests: `tests/common.sh`, `tests/test_burnout.sh`, `tests/test_edf_cooldown.sh`, `tests/test_fifo.sh`, `tests/test_heap.sh`, `tests/test_log_format.sh`, `tests/test_makefile.sh`, `tests/test_parsing.sh`, `tests/test_readme.sh`, `tests/test_stress.sh` (10 archivos)
- Otro: `guides/.DS_Store`

Comando/evidencia: `find /home/laviles/External_sources/codexion -maxdepth 3 -type f | sort` (34 archivos).

### Código/entregables de implementación
- No se encontraron archivos `*.c`, `*.h` ni `Makefile`.
- No se encontraron includes C (`#include`) dentro de `codexion/`.

Evidencia:
- `find /home/laviles/External_sources/codexion -type f \( -name '*.c' -o -name '*.h' -o -name 'Makefile' \)` → sin resultados.
- `grep -R "#include" /home/laviles/External_sources/codexion` → sin resultados.

## 2) ¿Hay guía completa?

**Sí, hay guía completa (material pedagógico/plan).**

Evidencia:
- `CODEXION_MASTER_GUIDE.md` (200 líneas) define el proyecto y un plan de 7 días en 10 partes.
- Las 10 partes existen en EN y ES (`guides/en/*`, `guides/es/*`), cubriendo: comprensión/setup, parseo, heap, tiempo/log, hilos/esqueleto, adquisición de dongles/mutex/condvars/FIFO, EDF/cooldown, monitor/burnout, cleanup/tests/hardening, README/defensa.
- Conteo de líneas (total 3391 en md+tests): master guide + 20 guías + 10 scripts de test.

## 3) ¿Hay implementación completa?

**No. No hay implementación C completa (ni parcial en código fuente) dentro de este paquete.**

Evidencia:
- Ausencia total de `*.c`, `*.h`, `Makefile` (ver sección 1).
- El contenido ejecutable presente son scripts de test bash (`tests/*.sh`) y textos/guías con snippets ilustrativos en Markdown.
- `tests/test_heap.sh` espera que el usuario provea `HEAP_SRC` y `TEST_MAIN` externos ("your heap implementation file(s)", "your standalone test main"), lo cual confirma que el código a testear no viene en el paquete.

## 4) Qué es este material (clasificación)

- **Tipo:** guía educativa + suite de tests de caja negra/estructura + PDFs de subject.
- **No es:** entrega de proyecto Codexion con código fuente.
- **Uso seguro:** referente externo para contrastar comportamiento esperado y checklist de pruebas; NO copiar diseño/código al diseño propio sin validar contra el subject real.

## 5) Contraste de subjects incluidos vs subject canónico (fuente de verdad)

Fuente de verdad (actualizada 2026-12-04): `docs/Codexion-Subject-v1.5-EN.md` (transcripción de `en.subject.pdf`, **Version 1.5**, EN). El ES v1.0 (`docs/Codexion-Subjct-12-26.md`) queda como referencia histórica.

PDFs y copias:
- `en.subject.pdf` (raíz del repo): "Codexion ... Version: 1.5" (EN) → **fuente de verdad**.
- `codexion.pdf` (externo): "Codexion ... Versión: 1.0" (ES) → histórico.
- `/tmp/ext_en_subject.txt` (externo): "Version: 1.2" (EN) → **obsoleto**.

Diferencias relevantes observadas (impactan layout/README/tests):

| Tema | ES v1.0 histórico (`docs/Codexion-Subjct-12-26.md`) | EN v1.5 canónico (`docs/Codexion-Subject-v1.5-EN.md`) | Master guide externo (v1.2) |
|---|---|---|---|
| Versión | 1.0 | **1.5** | Basado en EN v1.2 |
| Archivos a entregar / ubicación | `Makefile, *.c, *.h` en `coders/` | `Makefile` en raíz; `*.c/*.h` en carpeta a elección (elegimos `coders/` plano) | Asumía EN v1.2 ("folder of your choice") |
| README idioma | inglés recomendado | **inglés obligatorio** | Asumía inglés obligatorio (EN v1.2) |
| Primera línea README | Español: `Este proyecto ha sido creado...` | Inglés: `This project has been created...` | Usa la versión EN en `tests/test_readme.sh` |
| Funciones autorizadas | sin `pthread_cond_signal` / `clock_gettime` | **incluye** `pthread_cond_signal` y `clock_gettime` | No las contempla (v1.2) |
| Tie-breaker EDF | no exigido | **obligatorio** (regla propia en `SPECS.md`) | No lo contempla (v1.2) |

Implicación: con la fuente de verdad ahora en EN v1.5, los tests externos `test_makefile.sh` y `test_readme.sh` quedan **más alineados** (root/first-line EN) que contra el ES v1.0. Pero siguen sin cubrir el tie-breaker EDF ni las funciones `pthread_cond_signal`/`clock_gettime` agregadas en v1.5.

## 6) Conclusión de auditoría

- **Guía completa:** SÍ.
- **Implementación completa:** NO (no hay código C/Makefile).
- **Riesgo principal si se usa como referencia:** mezclar convenciones de la guía/EN v1.2 con requisitos de EN v1.5. Los puntos críticos a validar contra `docs/Codexion-Subject-v1.5-EN.md` son: `clock_gettime`, `pthread_cond_signal`, tie-breaker EDF y layout.
- **Acción recomendada:** usar solo como checklist de comportamiento; validar cada regla contra `docs/Codexion-Subject-v1.5-EN.md` (y `docs/SPECS.md`) antes de adoptar decisiones.

## 7) Actualización 2026-12-04 — EN v1.5 como fuente de verdad

- Se agregó `docs/Codexion-Subject-v1.5-EN.md` como canónico (extraído de `en.subject.pdf`, Version 1.5).
- `docs/Codexion-Subjct-12-26.md` (ES v1.0) queda marcado como histórico/superseded.
- Delta real v1.2 → v1.5: versión, alta de `pthread_cond_signal` y `clock_gettime`, y **tie-breaker EDF obligatorio**.
- Delta v1.0 → v1.2 que se mantiene: layout con `Makefile` en raíz y fuentes en carpeta a elección; README en inglés obligatorio.
