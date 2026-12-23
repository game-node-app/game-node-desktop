# Bundled font assets

`Roboto-Variable.ttf` is copied verbatim from `ui/src/assets/fonts/Roboto-Variable.ttf`
(SIL Open Font License 1.1, see `licenses/Roboto-OFL-1.1.txt`).

The Linux `ui` host opens registered font files with FreeType's default instance and has
no variation-axis control, so a variable font only renders its default 400 instance.
The four static instances used by the React UI (`font-weight` 400, 500, 600, 700) are
generated with fontTools:

```sh
python3 -m pip install fonttools==4.69.1
for w in 400:Regular 500:Medium 600:SemiBold 700:Bold; do
  weight=${w%%:*}; name=${w##*:}
  python3 -m fontTools.varLib.instancer Roboto-Variable.ttf wght=$weight -o "Roboto-$name.ttf"
done
```

The instances are registered on face slots `ui.FACE_USER + 0..3` by
`gn.uikit.font_set()` / `gn.uikit.font_set_in(dir)`.
