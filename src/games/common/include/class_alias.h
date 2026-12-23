#ifndef LINK_ENTITY_TO_CLASS
#error Expected cbase.h to define the client registration macro
#endif
#define SFM_TF_CLIENT_CLASS_OBJECT_IMPL(name) __g_##name##ClientClass
#define SFM_TF_CLIENT_CLASS_OBJECT(name) SFM_TF_CLIENT_CLASS_OBJECT_IMPL(name)
#undef LINK_ENTITY_TO_CLASS
#define LINK_ENTITY_TO_CLASS( localName, className )						\
	static C_BaseEntity *C##className##Factory( void )						\
	{																		\
		return static_cast< C_BaseEntity * >( new className );				\
	};																		\
	class C##localName##Foo													\
	{																		\
	public:																	\
		C##localName##Foo( void )											\
		{																	\
			GetClassMap().Add( #localName, #className, sizeof( className ),	\
				&C##className##Factory );									\
		}																	\
	};																		\
	static C##localName##Foo g_C##localName##Foo;
