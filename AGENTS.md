# ViewTouch — instructions for AI coding agents

## Translations (i18n): required for every user-visible string

ViewTouch is multilingual. Never leave a user-facing string hardcoded in Spanish
(or any non-English language) in source code. Write source strings in **English**
and translate them through the i18n layer.

### Where strings live

- QML: `qsTr("English phrase")` (or `qsTr("%n item(s)", "", count)` for plurals).
- C++: `tr("English phrase")` / `translate("context", "...")` / `QT_TR_NOOP(...)`.
- Printed tickets: `ctx.tr("English phrase")` in `print/tickets.cpp`.
- Admin form options (`options({{"value", "Text"}, ...})`), page-editor fields
  in `layout/schema.cpp`, and starter pages/menus in `seed/` are extracted too.
- Translations: `modern/i18n/<lang>.json` (`en.json`, `es.json`, `fr.json`,
  `pt.json`, `zh.json`). Keys are the exact English source phrase; values are the
  translation, or `{"one": "...", "other": "..."}` for plural phrases with `%n`.
- Do **not** edit strings in the generated/runtime data folder as the permanent
  fix. Store overrides in `<data-dir>/translations/<lang>.json` are only for a
  store's own custom button labels; built-in phrases go in `modern/i18n/`.

### Rules

- English source text is the default/fallback. It must be natural English via
  `qsTr`/`tr`, never a Spanish literal hidden in code.
- Keep every placeholder exactly (`%1`, `%2`, `%n`, ...). A translation must have
  the same placeholders as its English key (singular `one` may omit `%n`).
- Prefer complete sentences with placeholders over concatenated fragments, so
  translators can reorder words.
- Use `%n` + a `{"one", "other"}` object for countable plurals.
- Spanish is **neutral Latin American Spanish with consistent tuteo** (toca,
  elige, escribe, pulsa), no vosotros/ordenador/fichero/vale.
- Do not translate proper names/brands (ViewTouch, Stripe, Android, VT Ai, etc.)
  or user-entered data (menu item names, customer names).
- POS glossary: check=cuenta; settle=cobrar/cerrar cuenta; void=anular;
  comp=cortesía; tip=propina; gratuity=propina; tender=forma de pago; split
  check=dividir cuenta; order=pedido; kitchen ticket=comanda; receipt=recibo;
  store=tienda; settings=configuración; page=página; zone=zona; shift=turno;
  clock in/out=registrar entrada/salida; time clock=reloj de asistencia;
  employee=empleado; staff=personal; manager=gerente; owner=propietario;
  maintainer=mantenedor; drawer=cajón; bank=fondo de caja; pay out=salida de
  efectivo; pay in=entrada de efectivo; refund=reembolso; return=devolución;
  net sales=ventas netas; tax=impuesto; item=artículo; menu item=artículo del
  menú; modifier=modificador; choice=opción; inventory=inventario; waste=merma;
  vendor=proveedor; gift card=tarjeta de regalo; house account=cuenta interna;
  guest/customer=cliente; seat=asiento; table=mesa; floor plan=plano de salón;
  meal period=periodo de comida; checklist=lista de verificación; takeout=para
  llevar; dine-in=comer aquí; phone order=pedido telefónico; kiosk=kiosco;
  self-order=autopedido; kitchen display=pantalla de cocina; backup=copia de
  seguridad; update=actualización; sold out=agotado; waitlist=lista de espera;
  schedule=horario; time off=tiempo libre; swap=intercambio de turno;
  forecast=pronóstico; rush=hora pico.
- Buttons: Guardar, Cancelar, Listo, Cobrar, Anular, Imprimir, Agregar, Quitar,
  Cerrar, Abrir, Restablecer, Editar, Eliminar, Atrás, Siguiente, Finalizar,
  Iniciar, Detener.

### After adding or changing UI strings

From `modern/`:

```sh
python3 tools/i18n.py missing es   # phrases still lacking Spanish
python3 tools/i18n.py check es     # placeholders/types validation
python3 tools/i18n.py stale es     # unused entries (optional cleanup)
```

Add translations to `modern/i18n/es.json` (required; the `i18n_es` test checks
every extracted phrase has Spanish with matching placeholders). Where practical,
update `fr.json`, `pt.json`, `zh.json` too, or use:

```sh
python3 tools/i18n.py add-all new.json
```

where `new.json` is `{"English phrase": ["es", "fr", "pt", "zh"], ...}`.

Run the relevant i18n tests before finishing. If you change wording in a test's
expected Spanish output, update that test too.

### Multi-language runtime notes

- Each screen uses the logged-in employee's language, else the store language;
  guests/customer display/receipts use the store language.
- `i18n::Scope` switches language per server operation/terminal.
- Pseudo-language `qps` expands/accentuates phrases in `[ ]` to find layout
  overflow; untranslated strings stay unbracketed.
