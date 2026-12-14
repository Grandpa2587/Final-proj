# GitHub update checklist

## 1. Replace the repository contents

Open the existing `Final-proj` GitHub repository and update the root so it contains the files in this package:

- `index.html`
- `styles.css`
- `smartflow_arduino_code.ino`
- `prototype.webp`
- `smartflow-circuit.webp`
- `intersection-detail.webp`
- `README.md`
- `GITHUB-UPLOAD-GUIDE.md`
- `PRESENTATION-CHEAT-SHEET.md`
- `archive/` (optional historical copies; not used by the live webpage)

Remove or replace the old root-level versions of `index.html` and `styles.css`. Remove the old `smartflow_Tyler_Tran_code.ino` from the root so nobody accidentally uploads the superseded four-sensor sketch. It is retained in `archive/` in this package.

The old root-level `tinkercad.png`, `image(1).webp` and `code.png` are not used by the revised site because they show earlier experiments. Keep them only in `archive/` if you want to preserve the project history.

## 2. Upload using the GitHub website

1. Open the repository.
2. Choose **Add file → Upload files**.
3. Drag in the contents of this package, keeping the directory structure (especially `archive/`).
4. Commit the changes to the `main` branch with a message such as `Update SmartFlow documentation and two-sensor firmware`.

If the browser upload does not preserve a folder, create `archive/` in GitHub first or upload using GitHub Desktop.

## 3. Check GitHub Pages

1. Open **Settings → Pages**.
2. Under **Build and deployment**, select **Deploy from a branch**.
3. Select branch **main** and folder **/(root)**.
4. Save, then open the published site after GitHub finishes deploying.

For the existing repository name `Final-proj`, the usual project-page address is:

`https://grandpa2587.github.io/Final-proj/`

## 4. Check the published page

- Confirm the hero heading and navigation work.
- Confirm the circuit image and both prototype images load.
- Confirm the code download opens `smartflow_arduino_code.ino`.
- Confirm the Testing navigation item/section is gone; its reflection and verification notes are in Conclusion.
- Click **Print project** and check that the first printed page uses the prototype image. Do not rename or remove `id="prototypeImage"` from the image in `index.html`.
- Check the BOM and team information for any last-minute corrections.

## 5. Upload the Arduino sketch to the board

1. Open `smartflow_arduino_code.ino` in the Arduino IDE.
2. Select **Arduino Uno** and the correct COM/USB port.
3. Verify the physical wiring against the pin map in the webpage and the code comments.
4. Check that the 74HC04 is powered correctly (pin 14 to +5 V, pin 7 to GND). The documented gate connections are D11 → pin 1, pin 2 → Side 1 red LED; D12 → pin 3, pin 4 → Side 2 red LED. The green LEDs are driven directly from D11 and D12.
5. Verify each LED has a suitable series resistor. The 74HC04 is a logic IC, so do not assume a 220 Ω resistor is suitable for an LED driven from its output; check the exact IC datasheet/current and use a driver transistor if required.
6. Upload, open Serial Monitor at **9600 baud**, and demonstrate one approach at a time.

**Important:** the firmware pin map uses Sensor 2 TRIG on D7 because that is the pin shown in the December 14 circuit screenshot. The earlier pasted code used D5. If the physical wire is actually on D5, either move it to D7 or update `TRIG_2` in the sketch before uploading. The physical circuit must match the code.
