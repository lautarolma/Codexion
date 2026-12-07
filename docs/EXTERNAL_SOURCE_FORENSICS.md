# Forense de fuente externa — `/home/laviles/External_sources/codexion`

**Alcance (solo lectura):** `/home/laviles/External_sources/codexion`  
**Fecha:** 2026-12-04  
**Objetivo:** detectar errores/hallazgos concretos en guías/tests/snippets y dejar evidencia. No se modificó la fuente externa.

## Resumen ejecutivo

- No hay implementación C en el paquete (ver `docs/EXTERNAL_SOURCE_AUDIT.md`), así que no hay "bugs de implementación" que ejecutar.
- Sí hay **hallazgos en material de guía/test** que pueden inducir errores si se copian tal cual o si se evalúa contra el subject EN v1.5 (fuente de verdad: `docs/Codexion-Subject-v1.5-EN.md`; `docs/Codexion-Subjct-12-26.md` = ES v1.0 histórico).

## Hallazgos (con evidencia)

### F-01 (ALTO) — Snippet de cooldown usa `now` no definido / inconsistente con el modelo de tiempo
**Dónde:** `guides/en/06_dongles_mutexes_condvars_fifo.md:66`, `guides/es/06_dongles_mutexes_condvars_fifo.md:66`  
**Evidencia:**
```c
d->available_at = now + cooldown;      /* Part 7 */
```
**Pero en Part 7:** `guides/en/07_edf_and_cooldown.md:35` y `guides/es/07_edf_and_cooldown.md:35` usan:
```c
d->available_at = now_ms() + cooldown;
```
**Problema:** `now` no existe en el snippet ni en el contexto de la guía; además mezcla nomenclatura (`now` vs `now_ms()`/epoch). Un alumno que copie el snippet de Part 6 queda con código inválido o con una base de tiempo ambigua.  
**Impacto:** compila mal o, peor, cooldown calculado en una época/escala incorrecta.  
**Corrección esperada:** usar una única fuente de tiempo consistente (ej. `now_ms()` absoluto) y nombrarla igual en todos los snippets.

### F-02 (BAJO, actualizado 2026-12-04) — Guía/tests externos asumen EN v1.2; la fuente de verdad es EN v1.5
**Dónde (evidencia):**
- Master guide: `CODEXION_MASTER_GUIDE.md:5` razona con "EN v1.2" vs "ES v1.0".
- EN externo: `/tmp/ext_en_subject.txt` (v1.2) incluye "folder of your choice" y "Your README must be written in English".
- EN canónico actual: `docs/Codexion-Subject-v1.5-EN.md` (v1.5) mantiene ambas reglas.
- ES local: `docs/Codexion-Subjct-12-26.md` (v1.0, histórico) exigía `coders/` y README recomendado.

**Problema:** con v1.5 como fuente de verdad, el mismatch de layout/README ya **no** aplica (ambos coinciden con la guía). El riesgo remanente es que guía/tests fueron escritos para v1.2 y **no contemplan** los agregados de v1.5: tie-breaker EDF, `clock_gettime`, `pthread_cond_signal`.  
**Impacto:** decisiones tomadas desde la guía quedan incompletas; tests no validan el comportamiento nuevo.  
**Corrección esperada:** validar contra `docs/Codexion-Subject-v1.5-EN.md` + `docs/SPECS.md`; no asumir que la guía cubre v1.5.

### F-03 (MEDIO) — `test_readme.sh` solo valida estructura mínima; no valida contenido exigido por subject
**Dónde:** `tests/test_readme.sh:1-42`  
**Evidencia:** chequea existencia de README, primera línea EN exacta, headings, menciones de AI y palabras `deadlock/starvation/cooldown/mutex/burnout`.  
**Problema:** no verifica requisitos semánticos del subject (descripción real de la solución, instrucciones de build/run con args, recursos, y especialmente las dos secciones obligatorias de Codexion con contenido técnico correcto: "Blocking cases handled" / "Thread synchronization mechanisms").  
**Impacto:** un README placeholder puede pasar.  
**Nota:** el propio script lo admite ("Structure only"). No es bug, pero es limitación importante.

### F-04 (MEDIO) — Tests funcionales dependen de convenciones no especificadas por subject (código de salida en timeout)
**Dónde:** `tests/common.sh:16-35`, usado por casi todos los tests funcionales (`test_parsing.sh`, `test_fifo.sh`, etc.).  
**Evidencia:**
```sh
# Exit code 124 on timeout, else the command's exit code.
...
if [ "$rc" -ge 128 ]; then return 124; fi
```
**Problema:** en el fallback (sin comando `timeout`), cualquier terminación por señal (>=128) se normaliza a 124 "TIMEOUT/hang". Eso mezcla "proceso colgado/timeout" con "crash por señal". Además `test_parsing.sh` etiqueta `rc>=128` como CRASH, pero bajo fallback de `common.sh` nunca observará `>=128` porque ya fue convertido a 124.  
**Impacto:** diagnósticos falsos (crash reportado como hang). También es frágil en macOS/entornos sin `timeout` (el comentario del script reconoce la portabilidad).  
**Corrección esperada:** preservar el código original o devolver un código distinto para "killed by timeout" vs "died by signal".

### F-05 (BAJO) — `test_makefile.sh` no valida layout de entrega ni nombre del ejecutable contra el subject específico
**Dónde:** `tests/test_makefile.sh`  
**Evidencia:** asume `NAME=codexion` y Makefile en cwd; valida reglas/flags/relink, pero no verifica el layout elegido (`Makefile` en raíz + fuentes en `coders/` plano) ni el nombre del ejecutable contra el subject v1.5.  
**Impacto:** pasa un layout que no cumple nuestra decisión de entrega en `coders/`.

### F-06 (BAJO) — `test_parsing.sh` codifica decisiones ambiguas como obligatorias
**Dónde:** `tests/test_parsing.sh:31-45`  
**Evidencia:** rechaza `+5`, `0 coders`, espacio `" "`, `"12a"`, `"fifo "`, `"FIFO"`.  
**Problema:** varias son razonables, pero algunas (p. ej. aceptar `+5`, tratar espacios) son decisiones de implementación no fijadas textualmente por el subject. El propio material de guía (EN/ES Part 2) marca algunas como "decide y justifica" (`+5`, `-0`, `0` para ciertos campos).  
**Impacto:** riesgo de sobre-restricción si se toma como especificación formal.  
**Clasificación:** más "test opinionated" que bug.

### F-07 (BAJO) — Posible falso negativo en shell: parsing de `cpu` vacío
**Dónde:** `tests/test_edf_cooldown.sh:52-60`  
**Evidencia:**
```sh
cpu="$(/usr/bin/time -p ... | awk '/^user/ {print $2}')"
if [ -n "$cpu" ] && awk -v c="$cpu" 'BEGIN { exit !(c < 1.5) }'; then
```
**Problema:** si `cpu` queda vacío por formato inesperado de `time`, el script cae al branch de fallo (`high CPU ...`) en vez de `SKIP/indeterminado`.  
**Impacto:** falso negativo en entornos con `time` distinto.

### F-08 (INFO) — Mensaje de guía puede inducir a error de API en C (logger)
**Dónde:** `guides/en/05_threads_and_skeleton.md:121` ("Keep ALL prints... through `log_state` ... The moment a stray `printf` exists outside the mutex...").  
**Contraste:** subject v1.5 permite `printf`, `fprintf`, `write` (Cap. VI/tabla).  
**Problema:** no es un bug de código, pero la redacción puede hacer creer que `printf` está prohibido o que solo existe una API válida.  
**Impacto:** confusión menor; el riesgo real es usar print sin mutex.

### F-09 (MEDIO, nuevo en v1.5) — Guía/tests externos no cubren el tie-breaker EDF
**Dónde (evidencia):**
- `docs/Codexion-Subject-v1.5-EN.md` (Cap. VI) exige: *"The tie-breaker rule is required to ensure a fully deterministic EDF policy, even in edge cases."*
- `tests/test_edf_cooldown.sh` y `tests/test_fifo.sh` (externos, v1.2) no modelan deadlines iguales ni un desempate.

**Problema:** el requisito nuevo de v1.5 (tie-breaker) no está cubierto por el material externo ni por sus tests.  
**Impacto:** una implementación podría pasar los tests externos y aun así no ser determinista bajo deadlines iguales.  
**Corrección esperada:** agregar un test propio con deadlines iguales y verificar la regla de `docs/SPECS.md` (`deadline` ↑, empate por `coder_id` ↑).

### F-10 (BAJO, nuevo en v1.5) — `pthread_cond_signal` y `clock_gettime` no figuran en la guía/tests v1.2
**Dónde (evidencia):**
- La lista de funciones autorizadas de v1.2 (externa) **no** incluye `pthread_cond_signal` ni `clock_gettime`.
- v1.5 (`docs/Codexion-Subject-v1.5-EN.md`) las agrega.
- La guía forense previa solo menciona `pthread_cond_signal` para desaconsejarlo.

**Problema:** material escrito para v1.2 puede llevar a evitar funciones ahora permitidas, o a no aprovechar `clock_gettime` para deadlines monotónicos.  
**Impacto:** decisiones subóptimas (p. ej. seguir con `gettimeofday` para todo) o falsas restricciones autoimpuestas.  
**Corrección esperada:** actualizar checklist y no tratar la guía v1.2 como autoridad de funciones permitidas.

## Observaciones no-bug (útiles)

- La guía es buena en lo conceptual (deadlock, condvars, timedwait absoluto, monitor). Está alineada en gran parte con la lógica de philosophers/codexion.
- Los tests son útiles como smoke/stress tests, pero no sustituyen la especificación del subject.
- `pthread_cond_signal` ahora está permitido en v1.5, pero sigue siendo prudente preferir `broadcast` cuando la corrección de la cola no esté garantizada.

## Conclusión forense

- **Implementación completa para auditar:** NO (ausente).
- **Errores/hallazgos confirmados en material existente:** sí, principalmente F-01 (snippet inconsistente) y F-02/F-04/F-05 (desalineación/diagnóstico de tests frente a subject o portabilidad), más F-09/F-10 por agregados de v1.5.
- **Uso recomendado:** tomar como referencia de ideas y pruebas, pero adaptar/filtrar por `docs/Codexion-Subject-v1.5-EN.md` y `docs/SPECS.md` antes de adoptar cualquier regla.
