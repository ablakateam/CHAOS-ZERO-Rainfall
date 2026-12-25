"""R8. Close-up surface for the falling slabs.

python -B Scripts/WO5Editor.py BakeSlab8.py

Duplicates the three Spall6 concrete materials into /Game/Zero/Slab8 and adds
detail in real centimetres: mottling, pores, aggregate on the broken rim,
streaks and rain on faces that look up. Sources and meshes are not changed.
Short asset names stay the same, contact sounds are matched by them.
To rebuild, move Content/Zero/Slab8 away first.
"""
import hashlib
import json
from pathlib import Path

import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
OUT = ROOT / 'Tests/AIReview/RainfallR8/Slab8.json'
DEST = '/Game/Zero/Slab8'
TAG = 'RainfallSlab8'
LIB = u.EditorAssetLibrary
EDIT = u.MaterialEditingLibrary
MP = u.MaterialProperty

# Rest position times the scale of the piece, so grain never stretches.
SIZE = """
float3x3 M = DFToFloat3x3(GetInstanceToWorldDF(Parameters));
return Rest8.xyz*float3(length(M[0]),length(M[1]),length(M[2]));
"""

DETAIL = """
struct FGrain8
{
 float Hash(float3 p){p=frac(p*.3183099+.1);p*=17.;return frac(p.x*p.y*p.z*(p.x+p.y+p.z));}
 float Value(float3 x)
 {
  float3 i=floor(x),f=frac(x);f=f*f*(3.-2.*f);
  return lerp(lerp(lerp(Hash(i),Hash(i+float3(1,0,0)),f.x),lerp(Hash(i+float3(0,1,0)),Hash(i+float3(1,1,0)),f.x),f.y),
              lerp(lerp(Hash(i+float3(0,0,1)),Hash(i+float3(1,0,1)),f.x),lerp(Hash(i+float3(0,1,1)),Hash(i+float3(1,1,1)),f.x),f.y),f.z);
 }
};
FGrain8 G;
float3 P=Size8.xyz+137.;
float3 Dx=ddx(Where8.xyz),Dy=ddy(Where8.xyz);
float Foot=max(length(Dx),length(Dy));
float Fine=1.-smoothstep(.25,1.1,Foot),Mid=1.-smoothstep(1.4,5.,Foot);
float Rim=smoothstep(25.,44.,length(Local8.xy));
float Broad=G.Value(P/63.),Patch=G.Value(P/21.+7.),Lump=G.Value(P/6.3+3.),Grit=G.Value(P/1.35);
float Stone=smoothstep(.52,.64,G.Value(P/2.5+11.)),Tone=G.Value(floor(P/3.1)+.37);
float Pore=smoothstep(.79,.90,G.Value(P/1.9+29.))*Fine;
float Streak=G.Value(float3(P.xy/7.5,P.z/85.)+51.);
float Agg=Rim*Stone*Mid;
float High=(.62*(Lump-.5)*(1.+1.6*Rim)+.34*Agg)*Mid+(.13*(Grit-.5)-.30*Pore)*Fine;
float3 N=Parameters.TangentToWorld[2];
float3 A=cross(Dy,N),B=cross(N,Dx);
float Det=dot(Dx,A);
float3 Slope=sign(Det)*(ddx(High)*A+ddy(High)*B);
float3 Bent=normalize(max(abs(Det),1.e-9)*N-clamp(Slope,-1.6*abs(Det),1.6*abs(Det)));
float3 T=mul(Parameters.TangentToWorld,Bent);
Normal=normalize(float3(Normal8.xy+T.xy,max(.2,Normal8.z*T.z)));
float Up=saturate(Bent.z*1.35-.18);
float Wet=Up*(.30+.70*smoothstep(.40,.66,.6*Patch+.4*Broad));
Rough=saturate(lerp(Rough8+.10*(Grit-.5)*Fine+.05,.24+.10*Patch,Wet*.85));
float3 Tint=lerp(float3(.70,.74,.79),float3(1.05,.99,.91),smoothstep(.22,.78,Broad));
float Shade=(.70+.36*Patch+.20*Lump*Mid)*(1.-.26*smoothstep(.50,.82,Streak)*(1.-Up))*(1.-.42*Pore);
float3 Out8=Base8.rgb*Tint*Shade;
Out8=lerp(Out8,Base8.rgb*lerp(float3(.50,.49,.48),float3(1.24,1.12,.97),Tone),Agg*.62);
return Out8*(1.-.40*Wet);
"""


def need(ok, why):
    if not ok:
        raise RuntimeError('Slab8 ' + why)


def package(path):
    return ROOT / 'Content' / (path.removeprefix('/Game/') + '.uasset')


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def props(obj, **values):
    for k, v in values.items():
        obj.set_editor_property(k, v)
    return obj


def link(a, out, b, key):
    need(EDIT.connect_material_expressions(a, out, b, key), 'link ' + key)


def attach(mat):
    def expr(cls, x, y, **fields):
        return props(EDIT.create_material_expression(mat, cls, x, y), **fields)

    def feed(pin, fallback):
        node = EDIT.get_material_property_input_node(mat, pin)
        if node is None:
            return fallback(), ''
        return node, EDIT.get_material_property_input_node_output_name(mat, pin)

    def flat():
        return expr(u.MaterialExpressionConstant3Vector, 60, 1500, constant=u.LinearColor(0, 0, 1, 0))

    def dull():
        return expr(u.MaterialExpressionConstant, 60, 1620, r=.82)

    base = feed(MP.MP_BASE_COLOR, flat)
    need(isinstance(base[0], u.MaterialExpressionCustom), 'expected the Spall6 colour')
    normal, rough = feed(MP.MP_NORMAL, flat), feed(MP.MP_ROUGHNESS, dull)
    rest = expr(u.MaterialExpressionPreSkinnedPosition, -620, 1200)
    size = expr(u.MaterialExpressionCustom, -380, 1200, code=SIZE, description='Piece size in centimetres',
                output_type=u.CustomMaterialOutputType.CMOT_FLOAT3, inputs=[props(u.CustomInput(), input_name='Rest8')])
    link(rest, '', size, 'Rest8')
    carried, local = (expr(u.MaterialExpressionVertexInterpolator, -120, y) for y in (1200, 1320))
    link(size, '', carried, '')
    link(rest, '', local, '')
    where = expr(u.MaterialExpressionWorldPosition, -120, 1440,
                 world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE)
    sources = dict(Base8=base, Normal8=normal, Rough8=rough, Size8=(carried, ''), Local8=(local, ''), Where8=(where, ''))
    block = expr(u.MaterialExpressionCustom, 760, 1200, code=DETAIL, description='Concrete close up',
                 output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
                 inputs=[props(u.CustomInput(), input_name=k) for k in sources],
                 additional_outputs=[
                     props(u.CustomOutput(), output_name='Normal', output_type=u.CustomMaterialOutputType.CMOT_FLOAT3),
                     props(u.CustomOutput(), output_name='Rough', output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)])
    for key, (node, port) in sources.items():
        link(node, port, block, key)
    for port, pin in (('return', MP.MP_BASE_COLOR), ('Normal', MP.MP_NORMAL), ('Rough', MP.MP_ROUGHNESS)):
        ok = EDIT.connect_material_property(block, port, pin) or (port == 'return' and EDIT.connect_material_property(block, '', pin))
        need(ok, 'output ' + port)


def main():
    need(not u.SourceControl.is_enabled(), 'use -nop4')
    need(not LIB.does_directory_exist(DEST) or not LIB.list_assets(DEST), 'exists. Move it away first')
    LIB.make_directory(DEST)
    rows = []
    for name in ('M_Cast32', 'M_Pier', 'M_Masonry'):
        src = '/Game/Zero/Spall6/' + name
        before = digest(package(src))
        source = u.load_asset(src)
        need(isinstance(source, u.Material), src)
        mat = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, DEST, source)
        need(isinstance(mat, u.Material), name)
        need(mat.get_editor_property('tangent_space_normal'), 'expected tangent normals')
        attach(mat)
        LIB.set_metadata_tag(mat, TAG, hashlib.sha256((before + SIZE + DETAIL).encode()).hexdigest())
        need(LIB.save_loaded_asset(mat, False), name)
        need(digest(package(src)) == before, 'source changed')
        rows.append(dict(source=src, source_sha256=before, path=DEST + '/' + name, sha256=digest(package(DEST + '/' + name))))
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(dict(materials=rows, scope='Graph only. Check shader compilation and look in the cooked game.'),
                              indent=2) + '\n', encoding='utf-8', newline='\n')
    u.log('SLAB8_OK')


main()
