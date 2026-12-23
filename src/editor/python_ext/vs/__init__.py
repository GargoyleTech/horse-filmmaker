'''
valve - Valve python module
'''

# Importing the valve_pyd binary will import a number of binary
# python modules corresponding to the <module>.py files in this directory
# but named _<module>.  It then imports the <module>.py file
import valve_pyd

# Importing datamodel_pyd does the same thing but some applications,
# e.g. sfm, sceneviewer, already have the binary linked in so loading
# the .pyd DLL will not work.  This is because datamodel has static
# libs and symbol tables, etc...
# So, if __main__.gLoadDataModel is defined and false, the import is
# not done.  Otherwise the import is done.
bLoadDataModel = True
try:
	import __main__
	if __main__.gLoadDataModel:
		bLoadDataModel = True
	else:
		bLoadDataModel = False
except:
	pass

if bLoadDataModel:
	import datamodel_pyd

	def UnloadDataModelFiles():
		g_pDmElementFramework.SetOperators( [] )
		for i in range( g_pDataModel.NumFileIds() ):
			g_pDataModel.UnloadFile( g_pDataModel.GetFileId( i ) )
		g_pDataModel.UnloadFile( DMFILEID_INVALID )

	import atexit

	atexit.register( UnloadDataModelFiles )
