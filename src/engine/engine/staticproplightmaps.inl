#ifndef DEDICATED

class CStaticPropLightmapRegenerator : public ITextureRegenerator
{
public:
	CStaticPropLightmapRegenerator( const HardwareTexels::MeshHeader_t &mesh, ImageFormat format, const byte *pTexels )
		: m_nWidth( mesh.m_nWidth ), m_nHeight( mesh.m_nHeight ), m_Format( format )
	{
		m_Texels.AddMultipleToTail( mesh.m_nBytes, pTexels );
	}

	void RegenerateTextureBits( ITexture *, IVTFTexture *pVTF, Rect_t * ) override
	{
		const byte *pTexels = m_Texels.Base();
		int width = m_nWidth, height = m_nHeight;
		while ( width > pVTF->Width() || height > pVTF->Height() )
		{
			pTexels += ImageLoader::GetMemRequired( width, height, 1, m_Format, false );
			width = MAX( 1, width >> 1 );
			height = MAX( 1, height >> 1 );
		}
		for ( int mip = 0; mip < pVTF->MipCount(); ++mip )
		{
			ImageLoader::ConvertImageFormat( pTexels, m_Format, pVTF->ImageData( 0, 0, mip ),
				pVTF->Format(), width, height );
			pTexels += ImageLoader::GetMemRequired( width, height, 1, m_Format, false );
			width = MAX( 1, width >> 1 );
			height = MAX( 1, height >> 1 );
		}
	}

	void Release() override { delete this; }

private:
	int m_nWidth, m_nHeight;
	ImageFormat m_Format;
	CUtlVector<byte> m_Texels;
};

static void LoadStaticPropLightmaps( IHandleEntity *pProp, const studiohdr_t &hdr,
	const studiohwdata_t &hwData, CColorMeshData &colorData )
{
	using namespace HardwareTexels;
	char fileName[MAX_PATH];
	FileName( fileName, sizeof( fileName ), StaticPropMgr()->GetStaticPropIndex( pProp ) );
	FileHandle_t file = g_pFileSystem->Open( fileName, "rb", "GAME" );
	if ( !file )
		return;

	const int size = g_pFileSystem->Size( file );
	CUtlVector<byte> data;
	if ( size >= static_cast<int>( sizeof( FileHeader_t ) ) )
		data.SetCount( size );
	const int nRead = data.Count() ? g_pFileSystem->Read( data.Base(), data.Count(), file ) : 0;
	g_pFileSystem->Close( file );
	if ( nRead < static_cast<int>( sizeof( FileHeader_t ) ) || nRead != size )
		return;

	const byte *pData = data.Base();
	const uint32 fileSize = nRead;
	const FileHeader_t &header = *reinterpret_cast<const FileHeader_t *>( pData );
	if ( header.m_nVersion != VERSION || header.m_nChecksum != static_cast<uint32>( hdr.checksum ) ||
		 header.m_nMeshes > ( fileSize - sizeof( FileHeader_t ) ) / sizeof( MeshHeader_t ) )
		return;

	const ImageFormat format = static_cast<ImageFormat>( header.m_nTexelFormat );
	if ( format != IMAGE_FORMAT_RGB888 && format != IMAGE_FORMAT_BGR888 &&
		 format != IMAGE_FORMAT_RGBA8888 && format != IMAGE_FORMAT_BGRA8888 && format != IMAGE_FORMAT_BGRX8888 )
		return;

	const MeshHeader_t *pMeshes = reinterpret_cast<const MeshHeader_t *>( pData + sizeof( FileHeader_t ) );
	const uint32 dataStart = sizeof( FileHeader_t ) + header.m_nMeshes * sizeof( MeshHeader_t );
	uint32 firstMesh = 0;
	while ( firstMesh < header.m_nMeshes && pMeshes[firstMesh].m_nLod != hwData.m_RootLOD )
		++firstMesh;
	if ( header.m_nMeshes - firstMesh != colorData.m_nMeshes )
		return;

	const uint32 maxWidth = g_pMaterialSystemHardwareConfig->MaxTextureWidth();
	const uint32 maxHeight = g_pMaterialSystemHardwareConfig->MaxTextureHeight();
	for ( int i = 0; i < colorData.m_nMeshes; ++i )
	{
		const MeshHeader_t &mesh = pMeshes[firstMesh + i];
		if ( !mesh.m_nWidth || !mesh.m_nHeight || mesh.m_nWidth > maxWidth || mesh.m_nHeight > maxHeight ||
			 mesh.m_nOffset < dataStart || mesh.m_nOffset > fileSize || mesh.m_nBytes > fileSize - mesh.m_nOffset )
			return;

		const int texelBytes = ImageLoader::GetMemRequired( mesh.m_nWidth, mesh.m_nHeight, 1, format, true );
		if ( texelBytes <= 0 || mesh.m_nBytes != static_cast<uint32>( texelBytes ) )
			return;
	}

	MaterialLock_t lock = materials->Lock();
	static uint32 s_nLightmapTexture = 0;
	for ( int i = 0; i < colorData.m_nMeshes; ++i )
	{
		const MeshHeader_t &mesh = pMeshes[firstMesh + i];
		char textureName[64];
		V_snprintf( textureName, sizeof( textureName ), "__static_prop_lightmap_%u", ++s_nLightmapTexture );
		ITexture *pTexture = materials->CreateProceduralTexture( textureName, TEXTURE_GROUP_LIGHTMAP,
			mesh.m_nWidth, mesh.m_nHeight, IMAGE_FORMAT_BGRX8888,
			TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT | TEXTUREFLAGS_TRILINEAR |
			TEXTUREFLAGS_NOLOD | TEXTUREFLAGS_ALL_MIPS | TEXTUREFLAGS_SINGLECOPY );
		if ( IsErrorTexture( pTexture ) )
			continue;

		pTexture->AddRef();
		pTexture->SetTextureRegenerator( new CStaticPropLightmapRegenerator( mesh, format, pData + mesh.m_nOffset ) );
		pTexture->Download();
		colorData.m_pMeshInfos[i].m_pLightmap = pTexture;
	}
	materials->Unlock( lock );
}

#endif // DEDICATED
