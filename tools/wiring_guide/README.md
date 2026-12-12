# Wiring guide generator

Makes `hardware-build-day-starter-1/hardware-build-day-starter/WIRING_STEP_BY_STEP.docx`.
If a pin changes, edit `PARTS` in `gen.py` (and the tables in `make_doc.js`), then from this folder:

    python3 gen.py && node shot.js && node make_doc.js ../../hardware-build-day-starter-1/hardware-build-day-starter/WIRING_STEP_BY_STEP.docx

Needs Playwright with Chromium (pictures) and the `docx` npm package (Word file).
