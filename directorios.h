#include "ficheros.h"


#include <sys/time.h> ///Pobando para quitar warning al ompilar


#define TAMNOMBRE 60 //tamaño del nombre de directorio o fichero, en Ext2 = 256
struct entrada {
  char nombre[TAMNOMBRE];
  unsigned int ninodo;
};

void mostrar_error_buscar_entrada(int error);

#define ERROR_CAMINO_INCORRECTO (-2)
#define ERROR_PERMISO_LECTURA (-3)
#define ERROR_NO_EXISTE_ENTRADA_CONSULTA (-4)
#define ERROR_NO_EXISTE_DIRECTORIO_INTERMEDIO (-5)
#define ERROR_PERMISO_ESCRITURA (-6)
#define ERROR_ENTRADA_YA_EXISTENTE (-7)
#define ERROR_NO_SE_PUEDE_CREAR_ENTRADA_EN_UN_FICHERO (-8)

//NIVEL 7
int extraer_camino(const char *camino, char *inicial, char *final, char *tipo);
int buscar_entrada(const char *camino_parcial, unsigned int *p_inodo_dir, unsigned int *p_inodo, unsigned int *p_entrada, char reservar, unsigned char permisos);

//NIVEL 8
#define TAMFILA 100
#define TAMBUFFER (TAMFILA*1000) //suponemos un máx de 1000 entradas, aunque debería ser SB.totInodos

int mi_creat(const char *camino, unsigned char permisos);
int mi_dir(const char *camino, char *buffer, char flag);
int mi_chmod(const char *camino, unsigned char permisos);
int mi_stat(const char *camino, struct STAT *p_stat);   /////TO-DO: añadir btime en el output correspondiente

//NIVEL 9
int mi_write(const char *camino, const void *buf, unsigned int offset, unsigned int nbytes);
int mi_read(const char *camino, void *buf, unsigned int offset, unsigned int nbytes);

// NIVEL 10
int mi_link(const char *camino1, const char *camino2);
int mi_unlink(const char *camino);


// OTRAS FUNCIONES ADICIONALES
int mi_unlink_recursivo(const char *camino);
int mi_renombrar(const char *camino, const char *nuevoNombre);
int mi_mover(const char *camino_origen, const char *camino_destino);
int mi_cp_f(const char *camino_origen, const char *camino_destino);
int mi_cp(const char *camino_origen, const char *camino_destino);