Import("env")
import sys
sys.path.insert(0, env.subst("$PROJECT_DIR")+"/tools")
from pack_assets import pack
pack()
