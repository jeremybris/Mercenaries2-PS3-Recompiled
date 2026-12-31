# The pictures of the setup window in the guide, for the kit's make_pictures.py. W: the work folder, comes from there. The copy of the game in them is made up and empty
import made_up as m
m.ID = 'BLUS30056'; m.SOME = {'PS3_GAME/USRDIR/EBOOT.BIN': 18208152, 'PS3_GAME/USRDIR/LOADING.WAD': 29440}
TITLE = 'Mercenaries 2'; EXE = 'Mercenaries 2.exe'
def image(d): m.image(d / 'My copy (USA).iso', title='Mercenaries 2: World in Flames', id='BLUS30056', films=7)
def all_there(d): image(d); m.archive7(d / m.RPCS3_7Z); m.system(d / 'PS3UPDAT.PUP')
SNAP = 'snap guide; close'
PICTURES = {'setup_all': dict(exe=EXE, fill=all_there, script=SNAP), 'setup_missing': dict(exe=EXE, fill=image, script=SNAP)}
