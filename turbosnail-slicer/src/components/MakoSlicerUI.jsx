import React, { useMemo, useState } from "react";
import { Slider } from "./ui/slider";
import { Switch } from "./ui/switch";
import { Input } from "./ui/input";
import { Select, SelectTrigger, SelectContent, SelectItem, SelectValue } from "./ui/select";
import { Tabs, TabsList, TabsTrigger, TabsContent } from "./ui/tabs";
import { Card, CardContent, CardHeader, CardTitle } from "./ui/card";
import { Button } from "./ui/button";
import { Download, Upload, Undo2, Redo2 } from "lucide-react";

// ------------------------------------------------------------
// 1) SETTINGS SCHEMA (small but representative subset) — extend per spec
// ------------------------------------------------------------
// Title on left, value control on right. Strict, ASCII-safe strings.

const schema = {
  tabs: [
    {
      id: "quality",
      title: "Quality",
      groups: [
        {
          id: "quality-core",
          title: "Core",
          fields: [
            {
              key: "layer_height",
              title: "Layer height",
              type: "range",
              min: 0.06,
              max: 0.56,
              step: 0.01,
              unit: "mm",
              default: 0.2
            },
            {
              key: "first_layer_height",
              title: "First layer height",
              type: "range",
              min: 0.05,
              max: 0.4,
              step: 0.01,
              unit: "mm",
              default: 0.2
            },
            {
              key: "line_width",
              title: "Line width (default)",
              type: "range",
              min: 0.1,
              max: 1.0,
              step: 0.01,
              unit: "mm",
              default: 0.42
            },
            {
              key: "resolution",
              title: "Resolution",
              type: "dropdown",
              options: ["0.006","0.008","0.01","0.012","0.015","0.02"],
              default: "0.012"
            },
            {
              key: "seam_position",
              title: "Seam position",
              type: "dropdown",
              options: ["aligned","nearest","random","back","aligned back"],
              default: "aligned"
            },
            {
              key: "scarf_joint",
              title: "Scarf joint",
              type: "toggle",
              default: true
            },
            {
              key: "scarf_joint_angle",
              title: "Scarf angle",
              type: "range",
              min: 0,
              max: 180,
              step: 1,
              unit: "deg",
              default: 155,
              visibleIf: { key: "scarf_joint", equals: true }
            }
          ]
        }
      ]
    },
    {
      id: "material",
      title: "Material",
      groups: [
        {
          id: "material-core",
          title: "Core",
          fields: [
            {
              key: "material_type",
              title: "Material type",
              type: "dropdown",
              options: [
                "PLA","TPU","PLA-CF","PLA-AERO","PVA","BVOH","SBS",
                "ABS","ASA","PC","PA","PA-CF","PA-GF","PA6-CF","PET-CF","PPS","PPS-CF","PPA-CF","PPA-GF","ABS-GF","ASA-Aero",
                "HIPS","PETG","PE","PP","EVA","PE-CF","PP-CF","PP-GF","PHA"
              ],
              default: "PLA"
            },
            {
              key: "nozzle_temp",
              title: "Nozzle temperature",
              type: "range",
              min: 150,
              max: 350,
              step: 1,
              unit: "C",
              default: 220
            },
            {
              key: "bed_temp",
              title: "Bed temperature",
              type: "range",
              min: 0,
              max: 120,
              step: 1,
              unit: "C",
              default: 55
            },
            {
              key: "filament_diameter",
              title: "Filament diameter",
              type: "dropdown",
              options: ["1.75mm","2.85mm","3.00mm"],
              default: "1.75mm"
            }
          ]
        }
      ]
    },
    {
      id: "machine",
      title: "Machine",
      groups: [
        {
          id: "machine-core",
          title: "Core",
          fields: [
            {
              key: "nozzle_diameter",
              title: "Nozzle diameter",
              type: "dropdown",
              options: ["0.2mm","0.25mm","0.3mm","0.4mm","0.5mm","0.6mm","0.8mm","1.0mm","1.2mm"],
              default: "0.4mm"
            }
          ]
        }
      ]
    }
  ]
};

const schemaConst = schema;

// ------------------------------------------------------------
// 2) VALIDATION RULES (example constraints)
// ------------------------------------------------------------
// a) layer height <= 50% of nozzle diameter
// b) material-specific nozzle temp ranges (PLA, ABS, PETG subset)

const MATERIAL_TEMP_RANGES = {
  PLA: { min: 190, max: 240, default: 220 },
  ABS: { min: 220, max: 280, default: 250 },
  PETG: { min: 220, max: 260, default: 240 }
};

function parseNozzle(text) {
  // "0.4mm" => 0.4
  const n = parseFloat(text.replace("mm", ""));
  return Number.isFinite(n) ? n : 0.4;
}

function validate(state) {
  const nozzle = parseNozzle(state["nozzle_diameter"] || "0.4mm");
  const maxLayerHeight = nozzle * 0.5;
  const layerOk = state["layer_height"] <= maxLayerHeight + 1e-6;

  let tempOk = true;
  let tempMsg = "";
  const material = String(state["material_type"] || "PLA");
  const mr = MATERIAL_TEMP_RANGES[material];
  if (mr) {
    const t = Number(state["nozzle_temp"]);
    if (t < mr.min || t > mr.max) {
      tempOk = false;
      tempMsg = `Nozzle temperature for ${material} should be between ${mr.min} and ${mr.max} C.`;
    }
  }

  return {
    ok: layerOk && tempOk,
    warnings: [
      !layerOk ? `Layer height must be <= 50% of nozzle diameter (${maxLayerHeight.toFixed(2)} mm).` : null,
      !tempOk ? tempMsg : null
    ].filter(Boolean)
  };
}

// ------------------------------------------------------------
// 3) RENDERERS — map field types to controls
// ------------------------------------------------------------

function FieldRow({ field, value, onChange, disabled }) {
  // Title is the control label; value control sits to the right
  return (
    <div className="grid grid-cols-2 gap-4 items-center py-1">
      <div className="text-sm select-none">{field.title}</div>
      <div className="flex items-center justify-end gap-3">
        {field.type === "range" && (
          <div className="flex items-center gap-3 w-full max-w-[420px]">
            <div className="w-64">
              <Slider
                disabled={disabled}
                value={[Number(value)]}
                min={field.min}
                max={field.max}
                step={field.step}
                onValueChange={(v) => onChange(Number(v[0]))}
              />
            </div>
            <div className="w-24">
              <Input
                disabled={disabled}
                type="number"
                value={value}
                onChange={(e) => onChange(Number(e.target.value))}
                className="text-right"
              />
            </div>
            <span className="text-xs opacity-60 w-8 text-right">{field.unit}</span>
          </div>
        )}

        {field.type === "toggle" && (
          <Switch checked={!!value} onCheckedChange={onChange} disabled={disabled} />
        )}

        {field.type === "dropdown" && (
          <Select value={String(value)} onValueChange={onChange}>
            <SelectTrigger className="w-[260px] justify-end">
              <SelectValue />
            </SelectTrigger>
            <SelectContent align="end" className="max-h-64">
              {field.options?.map((opt) => (
                <SelectItem key={opt} value={opt}>
                  {opt}
                </SelectItem>
              ))}
            </SelectContent>
          </Select>
        )}

        {field.type === "text" && (
          <Input
            type="text"
            value={String(value ?? "")}
            onChange={(e) => onChange(e.target.value)}
            className="text-right w-[320px]"
          />
        )}
      </div>
    </div>
  );
}

function GroupCard({ group, state, setState }) {
  return (
    <Card className="bg-transparent shadow-none border border-dashed">
      <CardHeader className="py-3">
        <CardTitle className="text-base">{group.title}</CardTitle>
      </CardHeader>
      <CardContent className="pt-0">
        {group.fields.map((f) => {
          const visible = f.visibleIf ? state[f.visibleIf.key] === f.visibleIf.equals : true;
          if (!visible) return null;
          const v = state[f.key] ?? f.default;
          return (
            <FieldRow
              key={f.key}
              field={f}
              value={v}
              onChange={(val) => setState({ [f.key]: val })}
            />
          );
        })}
      </CardContent>
    </Card>
  );
}

// ------------------------------------------------------------
// 4) MAIN COMPONENT
// ------------------------------------------------------------

export default function MakoSlicerUI() {
  const tabs = schemaConst.tabs;
  const initialState = useMemo(() => {
    const s = {};
    tabs.forEach((t) => t.groups.forEach((g) => g.fields.forEach((f) => { s[f.key] = f.default; })));
    return s;
  }, [tabs]);

  const [state, _setState] = useState(initialState);
  const [undo, setUndo] = useState([]);
  const [redo, setRedo] = useState([]);
  const [active, setActive] = useState(tabs[0]?.id || "quality");

  function setState(patch) {
    setUndo((u) => [...u, state]);
    setRedo([]);
    _setState((prev) => ({ ...prev, ...patch }));
  }

  function doUndo() {
    setUndo((u) => {
      if (!u.length) return u;
      const prev = u[u.length - 1];
      setRedo((r) => [...r, state]);
      _setState(prev);
      return u.slice(0, -1);
    });
  }

  function doRedo() {
    setRedo((r) => {
      if (!r.length) return r;
      const next = r[r.length - 1];
      setUndo((u) => [...u, state]);
      _setState(next);
      return r.slice(0, -1);
    });
  }

  // Validation warnings
  const { warnings } = validate(state);

  // Debug info
  console.log('Undo stack length:', undo.length);
  console.log('Redo stack length:', redo.length);

  // Import/Export presets (JSON)
  function onExport() {
    const data = JSON.stringify(state, null, 2);
    const blob = new Blob([data], { type: "application/json" });
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = "mako-preset.json";
    a.click();
    URL.revokeObjectURL(url);
  }

  function onImport(e) {
    const f = e.target.files?.[0];
    if (!f) return;
    const reader = new FileReader();
    reader.onload = () => {
      try {
        const obj = JSON.parse(String(reader.result));
        _setState((prev) => ({ ...prev, ...obj }));
      } catch (err) {
        console.error("Invalid preset file", err);
      }
    };
    reader.readAsText(f);
  }

  // Case-sensitive dropdown enforcement (no transform here — Select ensures it)

  return (
    <div className="min-h-screen p-6 bg-white/20 backdrop-blur">
      {/* Top Chrome: title acts like a button (as per spec) */}
      <div className="max-w-6xl mx-auto flex items-center justify-between mb-4">
        <div className="text-xl font-semibold">MakoSlicer UI</div>
        <div className="flex items-center gap-2">
          <Button variant="outline" size="sm" onClick={doUndo} title="Undo"><Undo2 className="h-4 w-4" /></Button>
          <Button variant="outline" size="sm" onClick={doRedo} title="Redo"><Redo2 className="h-4 w-4" /></Button>
          <Button variant="outline" size="sm" onClick={onExport}><Download className="h-4 w-4 mr-2"/>Export</Button>
          <label className="inline-flex items-center gap-2 text-sm border rounded px-3 py-2 cursor-pointer">
            <Upload className="h-4 w-4"/>
            <span>Import</span>
            <input type="file" accept="application/json" className="hidden" onChange={onImport}/>
          </label>
        </div>
      </div>

      {/* Warnings overlay (lens-floating, minimal) */}
      {warnings.length > 0 && (
        <div className="max-w-6xl mx-auto mb-3 text-xs text-red-700 border border-red-300 bg-red-50 px-3 py-2 rounded">
          {warnings.map((w, i) => (<div key={i}>• {w}</div>))}
        </div>
      )}

      <div className="max-w-6xl mx-auto">
        <Tabs value={active} onValueChange={setActive}>
          <TabsList className="grid grid-cols-3 w-full md:w-auto md:inline-grid md:grid-cols-6 gap-1 bg-transparent">
            {tabs.map((t) => (
              <TabsTrigger key={t.id} value={t.id} className="data-[state=active]:underline">
                {t.title}
              </TabsTrigger>
            ))}
          </TabsList>

          {tabs.map((t) => (
            <TabsContent key={t.id} value={t.id} className="mt-4">
              <div className="grid gap-4">
                {t.groups.map((g) => (
                  <GroupCard key={g.id} group={g} state={state} setState={(kv) => setState(kv)} />
                ))}
              </div>
            </TabsContent>
          ))}
        </Tabs>
      </div>

      {/* Debug preview of the current state */}
      <div className="max-w-6xl mx-auto mt-8">
        <Card className="bg-transparent shadow-none border border-dashed">
          <CardHeader className="py-3"><CardTitle className="text-base">Preset preview (JSON)</CardTitle></CardHeader>
          <CardContent>
            <pre className="text-xs whitespace-pre-wrap">{JSON.stringify(state, null, 2)}</pre>
          </CardContent>
        </Card>
      </div>
    </div>
  );
}