"""Non-destructive production asset audit. Run inside Unreal Editor 5.9."""
import csv, os, unreal

ROOTS=("/Game/HauntedKingdom","/Game/Environment","/Game/Props","/Game/Characters","/Game/Creatures","/Game/Materials")
REPORT_DIR=os.path.join(unreal.Paths.project_saved_dir(),"HauntedKingdom","Reports")
REPORT_PATH=os.path.join(REPORT_DIR,"environment_asset_audit.csv")
COLUMNS=("asset_path","asset_class","asset_bytes","triangles","lod_count","nanite_enabled","collision_present","material_slots","texture_dimensions","status","findings")

def prop(obj,name,default=None):
    try: return obj.get_editor_property(name)
    except Exception: return default

def inspect_mesh(mesh):
    findings=[]
    try:
        lods=int(mesh.get_num_lods())
        triangles=sum(int(mesh.get_num_triangles(i)) for i in range(lods))
    except Exception:
        lods,triangles=0,0
        findings.append("LOD/triangle statistics unavailable")
    settings=prop(mesh,"nanite_settings")
    enabled=prop(settings,"enabled") if settings else None
    nanite=str(bool(enabled)).lower() if enabled is not None else "unknown"
    if enabled is False: findings.append("Nanite disabled; review suitability")
    if enabled is None: findings.append("Nanite state unavailable through Python API")
    try:
        body=prop(mesh,"body_setup")
        collision=str(bool(body and body.get_editor_property("agg_geom"))).lower()
    except Exception:
        collision="unknown"
        findings.append("Collision data unavailable")
    try: slots=len(prop(mesh,"static_materials",[]))
    except Exception:
        slots=0
        findings.append("Material slot count unavailable")
    if lods<=1: findings.append("Single LOD; verify Nanite or author LOD chain")
    if triangles==0: findings.append("Triangle count unavailable or mesh empty")
    if collision=="false": findings.append("No aggregate collision; add simple collision if gameplay requires it")
    if slots==0: findings.append("No material slots")
    return triangles,lods,nanite,collision,slots,findings

def main():
    rows=[]
    seen=set()
    for root in ROOTS:
        try: paths=unreal.EditorAssetLibrary.list_assets(root,recursive=True,include_folder=False)
        except Exception as exc:
            unreal.log_warning("[HK Audit] Cannot scan %s: %s"%(root,exc)); continue
        for path in paths:
            if path in seen: continue
            seen.add(path)
            asset=unreal.EditorAssetLibrary.load_asset(path)
            if not asset:
                rows.append((path,"unloadable",0,0,0,"unknown","unknown",0,"","FAIL","Asset failed to load")); continue
            cls=asset.get_class().get_name()
            try: size=int(unreal.EditorAssetLibrary.get_file_size(path))
            except Exception: size=0
            triangles=lods=slots=0
            nanite=collision="n/a"
            dimensions=""
            findings=[]
            if isinstance(asset,unreal.StaticMesh):
                triangles,lods,nanite,collision,slots,findings=inspect_mesh(asset)
            elif isinstance(asset,unreal.Texture2D):
                w=prop(asset,"size_x",0); h=prop(asset,"size_y",0)
                dimensions="%sx%s"%(w,h)
                if not w or not h: findings.append("Texture dimensions unavailable")
            elif isinstance(asset,unreal.MaterialInterface) and cls=="Material":
                findings.append("Review master material PBR inputs and instance workflow")
            status="REVIEW" if findings else "PASS"
            rows.append((path,cls,size,triangles,lods,nanite,collision,slots,dimensions,status," | ".join(findings)))
    os.makedirs(REPORT_DIR,exist_ok=True)
    with open(REPORT_PATH,"w",newline="",encoding="utf-8") as output:
        writer=csv.writer(output); writer.writerow(COLUMNS); writer.writerows(rows)
    passed=sum(1 for row in rows if row[9]=="PASS")
    unreal.log("[HK Audit] %d assets: %d pass, %d review. Report: %s"%(len(rows),passed,len(rows)-passed,REPORT_PATH))
    unreal.log_warning("[HK Audit] Review results manually. This report does not certify visual quality, licensing, performance or runtime correctness.")

if __name__=="__main__": main()
