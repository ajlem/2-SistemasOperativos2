#include "directorios.h"

/* DEFINICIONES NECESARIAS PARA LA MEJORA DE CACHÉ DE DIRECTORIOS */
#define TAMNOMBRE 60
#define PROFUNDIDAD 32

#define USARCACHE 1 //0:sin caché, 1: última L/E, 2:tabla FIFO, 3:tabla LRU

struct UltimaEntrada{
    char camino [TAMNOMBRE*PROFUNDIDAD];
    int p_inodo;
    #if USARCACHE==3 // tabla LRU
        struct timeval ultima_consulta;
    #endif
};

#if USARCACHE==1 // Última L/E
static struct UltimaEntrada UltimaEntradaEscritura = {"", -1};
static struct UltimaEntrada UltimaEntradaLectura = {"", -1};
#endif 

//tabla caché directorios
#if (USARCACHE==2 || USARCACHE==3)
   #define CACHE_SIZE 3 // cantidad de entradas para la caché
   static struct UltimaEntrada UltimasEntradas[CACHE_SIZE];
#endif

/* --- --- --- ---*/

#define USARCACHE_BUSCARENTRADA 1 // 0: no usar buffer de entradas, 1: usar buffer en buscar_entrada()

/* ----------------------------------------
                  NIVEL 7
---------------------------------------- */

/**
 * @brief Extrae los valores correspondientes a los parámetros inicial, final y tipo a partir de una ruta.
 * 
 * @param camino Ruta completa que se desea analizar. Debe comenzar con '/'.
 * @param inicial Puntero donde se almacenará la primera parte del camino.
 * @param final Puntero donde se almacenará la parte restante del camino.
 * @param tipo Puntero donde se almacenará el tipo ('d' para directorio, 'f' para archivo).
 * 
 * @return int 
 * - EXITO (0): Si el camino es válido y se procesó correctamente.
 * - ERROR_CAMINO_INCORRECTO (-2): Si el camino no comienza con '/'.
 * 
 * @details
 * - Si el camino contiene más de un segmento (separado por '/'), se divide en `inicial` y `final`.
 * - Si el camino no contiene más barras, se considera que apunta a un archivo (`tipo = 'f'`).
 * - Si el camino termina en una barra, se considera que apunta a un directorio (`tipo = 'd'`).
 */
int extraer_camino(const char *camino, char *inicial, char *final, char *tipo) {
    if (camino[0] != '/') { // Verificar que la ruta comienza con '/'
        return ERROR_CAMINO_INCORRECTO;
    }

    char *segunda_barra = strchr(camino + 1, '/'); // Buscar la posición de la siguiente '/'

    if (segunda_barra) { // Si hay otra barra
        strncpy(inicial, camino + 1, strlen(camino) - strlen(segunda_barra) - 1); // Copiar la porción inicial entre el primera y segunda '/'
        strcpy(final, segunda_barra);

        if (final[0] == '/') { // si acaba en barra le asignamos tipo 'd' (directorio)
            *tipo = 'd';
        }
    }
    else { // Si no hay más barras
        strcpy(inicial, camino + 1);
        strcpy(final, "");
        *tipo = 'f';
    }

    return EXITO;
}


/**
 * @brief Método recursivo para buscar una entrada en el sistema de archivos.
 * 
 * Este método busca entrada a entrada hasta llegar a la ruta especificada en el parámetro `camino_parcial`.
 * Utiliza el método `extraer_camino` para dividir la ruta actual en segmentos y avanzar hacia el siguiente.
 * 
 * @param camino_parcial Ruta parcial o completa que se desea buscar.
 * @param p_inodo_dir Puntero al número de inodo del directorio padre donde se está buscando la entrada.
 * @param p_inodo Puntero al número de inodo de la entrada encontrada. Al finalizar, será el inodo correspondiente a la ruta buscada.
 * @param p_entrada Puntero al número de entrada recorrida hasta llegar a la entrada buscada.
 * @param reservar Indica si se debe crear la entrada si no existe (1 para crear, 0 para solo consultar).
 * @param permisos Permisos que se asignarán al fichero o directorio en caso de que se cree.
 * 
 * @return int 
 * - EXITO (0): Si se encuentra la entrada o se crea correctamente.
 * - FALLO (-1): Si ocurre algún error durante la operación.
 * - Otros códigos de error específicos:
 *   - ERROR_CAMINO_INCORRECTO (-2): Si el camino es inválido.
 *   - ERROR_PERMISO_LECTURA (-3): Si no se tienen permisos de lectura en el directorio padre.
 *   - ERROR_NO_EXISTE_ENTRADA_CONSULTA (-4): Si la entrada no existe en modo consulta.
 *   - ERROR_NO_EXISTE_DIRECTORIO_INTERMEDIO (-5): Si algún directorio intermedio no existe.
 *   - ERROR_PERMISO_ESCRITURA (-6): Si no se tienen permisos de escritura en el directorio padre.
 *   - ERROR_ENTRADA_YA_EXISTENTE (-7): Si la entrada ya existe en modo escritura.
 *   - ERROR_NO_SE_PUEDE_CREAR_ENTRADA_EN_UN_FICHERO (-8): Si se intenta crear una entrada en un fichero.
 * 
 * @details
 * - La función recorre las entradas del directorio padre (`p_inodo_dir`) buscando la entrada especificada.
 * - Si no encuentra la entrada y `reservar` es 1, intenta crearla como fichero o directorio según corresponda.
 * - Si la ruta contiene más segmentos, la función se llama recursivamente para avanzar al siguiente nivel.
 * - Al finalizar, `p_inodo` contendrá el número de inodo correspondiente a la ruta buscada.
 */
int buscar_entrada(const char *camino_parcial, unsigned int *p_inodo_dir, unsigned int *p_inodo, unsigned int *p_entrada, char reservar, unsigned char permisos) {
    struct superbloque SB;
    struct entrada entrada;
    struct inodo inodo_dir;
    char inicial[sizeof(entrada.nombre)];
    char final[strlen(camino_parcial)];
    char tipo;
    int cant_entradas_inodo, num_entrada_inodo;

    if (bread(posSB, &SB) == FALLO){
        fprintf(stderr, RED "buscar_entrada(): ERROR LECTURA SUPERBLOQUE" RESET);
    }

    // Si el camino es el directorio raíz
    if (!strcmp(camino_parcial, "/")){      // camino_parcial es “/”
        *p_inodo = SB.posInodoRaiz; //nuestra raiz siempre estará asociada al inodo 0
        *p_entrada = 0;
        return EXITO;
    }

    memset(inicial, 0, sizeof(entrada.nombre));
    memset(final, 0, strlen(camino_parcial));

    if (extraer_camino(camino_parcial, inicial, final, &tipo) < 0){
        return ERROR_CAMINO_INCORRECTO;
    }

    #if DEBUGLVL7
        fprintf(stderr, GRAY "[buscar_entrada() → inicial: %s, final: %s, reservar: %d]\n" RESET, inicial, final, reservar);
    #endif

   //buscamos la entrada cuyo nombre se encuentra en inicial
    leer_inodo(*p_inodo_dir, &inodo_dir);
    if ((inodo_dir.permisos & 4) != 4){ //Comprobación permisos de lectura
        return ERROR_PERMISO_LECTURA;
    }

    // inicializar el buffer de lectura con 0s
    //En nuestro caso: el buffer de lectura es un struct tipo entrada
    memset(entrada.nombre, 0, sizeof(entrada.nombre)); 

    cant_entradas_inodo = inodo_dir.tamEnBytesLog / sizeof(struct entrada);  //cantidad de entradas que contiene el inodo
    num_entrada_inodo = 0; //nº de entrada inicial

    if (cant_entradas_inodo > 0){
        #if USARCACHE_BUSCARENTRADA==0
        // leer entrada
        if (mi_read_f(*p_inodo_dir, &entrada, num_entrada_inodo * sizeof(struct entrada), sizeof(struct entrada)) == FALLO){ 
            return ERROR_PERMISO_LECTURA;
        }
         
        // Bucle de leer entradas hasta encontrar la entrada buscada o llegar al final
        while (num_entrada_inodo < cant_entradas_inodo && strcmp(inicial, entrada.nombre) != 0){
            num_entrada_inodo++;
            memset(entrada.nombre, 0, sizeof(entrada.nombre)); // previamente volver a inicializar el buffer de lectura con 0s
            //siguiente entrada
            if (mi_read_f(*p_inodo_dir, &entrada, num_entrada_inodo * sizeof(struct entrada), sizeof(struct entrada)) == FALLO) { 
                return ERROR_PERMISO_LECTURA;
            }
        }
        
       #elif USARCACHE_BUSCARENTRADA==1
        // MEJORA: leer bloques de entradas en vez de una a una
        struct entrada buffer_entradas[BLOCKSIZE / sizeof(struct entrada)];
        int offset = 0;
        int leidas = 0;
        int encontrada = 0;

        while (num_entrada_inodo < cant_entradas_inodo && !encontrada) {
            leidas = mi_read_f(*p_inodo_dir, buffer_entradas, offset, BLOCKSIZE);
            if (leidas < 0) {
                return ERROR_PERMISO_LECTURA;
            }
            int entradas_en_bloque = leidas / sizeof(struct entrada);

            for (int i = 0; i < entradas_en_bloque && num_entrada_inodo < cant_entradas_inodo; i++, num_entrada_inodo++) {
                if (strcmp(inicial, buffer_entradas[i].nombre) == 0) {
                    memcpy(&entrada, &buffer_entradas[i], sizeof(struct entrada));
                    encontrada = 1;
                    break;
                }
            }
            offset += BLOCKSIZE;
        }
        #endif
    }

    if ((strcmp(entrada.nombre, inicial)) && (num_entrada_inodo == cant_entradas_inodo)) { // la entrada no existe
        switch (reservar)
        {
            case 0: // modo consulta. Como no existe retornamos error
                return ERROR_NO_EXISTE_ENTRADA_CONSULTA;
                break;
            case 1: // modo escritura
                // Creamos la entrada en el directorio referenciado por *p_inodo_dir
                // si es fichero no permitir escritura
                if (inodo_dir.tipo == 'f'){
                    return ERROR_NO_SE_PUEDE_CREAR_ENTRADA_EN_UN_FICHERO;
                }
                // si es directorio comprobar que tiene permiso de escritura
                if ((inodo_dir.permisos & 2) != 2){
                    return ERROR_PERMISO_ESCRITURA;
                } else {
                    strcpy(entrada.nombre, inicial); 
                    if (tipo == 'd'){
                        if (!strcmp(final, "/")){
                            entrada.ninodo = reservar_inodo('d', permisos); 
                    #if DEBUGLVL7
                            printf(GRAY "[buscar_entrada() → reservado inodo %d tipo %c con permisos %d para %s]\n" RESET, entrada.ninodo, tipo, permisos, entrada.nombre);
                    #endif
                        }
                        else{ // no es el final de la ruta
                            return ERROR_NO_EXISTE_DIRECTORIO_INTERMEDIO;
                        }
                    }
                    else{   // es un fichero
                        entrada.ninodo = reservar_inodo('f', permisos); 
                    #if DEBUGLVL7
                        printf(GRAY "[buscar_entrada() → reservado inodo %d tipo %c con permisos %d para %s]\n" RESET, entrada.ninodo, tipo, permisos, entrada.nombre);
                    #endif
                    }

                    #if DEBUGLVL7
                        printf(GRAY "[buscar_entrada() → creada entrada: %s, %d] \n" RESET, inicial, entrada.ninodo);
                    #endif

                    // escribir la entrada en el directorio padre por el final
                    if (mi_write_f(*p_inodo_dir, &entrada, num_entrada_inodo * sizeof(struct entrada), sizeof(struct entrada)) < 0) {
                        if (entrada.ninodo != -1){ // entrada.inodo != -1
                            liberar_inodo(entrada.ninodo);
                    #if DEBUGLVL7
                            printf(GRAY "[buscar_entrada() → liberado inodo %i, reservado a %s\n" RESET, num_entrada_inodo, inicial);
                    #endif
                        }
                        return FALLO; //-1
                    }
                }
        }
    }

    if (strcmp(final, "") == 0 || strcmp(final, "/") == 0) {
        if ((num_entrada_inodo < cant_entradas_inodo) && (reservar == 1)) { // modo escritura y la entrada ya existe
            return ERROR_ENTRADA_YA_EXISTENTE;
        }

        // cortamos la recursividad
        *p_inodo = entrada.ninodo;
        *p_entrada = num_entrada_inodo;

        return EXITO; // 0
    }
    else {
        *p_inodo_dir = entrada.ninodo;
        return buscar_entrada(final, p_inodo_dir, p_inodo, p_entrada, reservar, permisos);
    }
    return EXITO; // 0
}


/**
 * @brief Muestra un mensaje de error por stderr según el código de error recibido de buscar_entrada().
 *
 * Esta función imprime un mensaje descriptivo en la salida de error estándar (stderr)
 * en función del código de error devuelto por la función buscar_entrada().
 *
 * @param error Código de error devuelto por buscar_entrada(). Los valores posibles son:
 *   - -2: Camino incorrecto.
 *   - -3: Permiso denegado de lectura.
 *   - -4: No existe el archivo o el directorio.
 *   - -5: No existe algún directorio intermedio.
 *   - -6: Permiso denegado de escritura.
 *   - -7: El archivo ya existe.
 *   - -8: No es un directorio.
 *
 * @return -
 */
void mostrar_error_buscar_entrada(int error) {
    switch (error) {
        case -2: fprintf(stderr, RED"Error: Camino incorrecto.\n"RESET); break;
        case -3: fprintf(stderr, RED"Error: Permiso denegado de lectura.\n"RESET); break;
        case -4: fprintf(stderr, RED"Error: No existe el archivo o el directorio.\n"RESET); break;
        case -5: fprintf(stderr, RED"Error: No existe algún directorio intermedio.\n"RESET); break;
        case -6: fprintf(stderr, RED"Error: Permiso denegado de escritura.\n"RESET); break;
        case -7: fprintf(stderr, RED"Error: El archivo ya existe.\n"RESET); break;
        case -8: fprintf(stderr, RED"Error: No es un directorio.\n"RESET); break;
    }
 }
 







 /* ----------------------------------------
                  NIVEL 8
---------------------------------------- */

/**
 * @brief Crea un fichero o directorio y su entrada de directorio en la ruta especificada.
 *
 * Esta función pertenece a la capa de directorios y permite crear un nuevo fichero o directorio,
 * junto con su correspondiente entrada en el directorio padre. Internamente, utiliza la función
 * buscar_entrada() con el parámetro reservar=1 para realizar la operación. Los directorios intermedios
 * deben existir previamente; en caso contrario, se producirá un error.
 *
 * Los posibles errores que puede devolver al usuario, a través de buscar_entrada(), son:
 * - Que algún directorio no tenga permiso de lectura.
 * - Que el directorio padre no tenga permiso de escritura.
 * - Que la entrada ya exista.
 * - Que no exista algún directorio intermedio.
 *
 * @param camino Ruta absoluta donde se creará el fichero o directorio.
 * @param permisos Permisos a asignar al nuevo fichero/directorio (valor entre 0 y 7).
 *
 * @return int
 * - EXITO (0) si la operación se realiza correctamente.
 * - FALLO (-1) si ocurre algún error (por ejemplo, permisos incorrectos, entrada ya existente, etc.).
 */
int mi_creat(const char *camino, unsigned char permisos) {
    
    mi_waitSem(); // --- ENTREGA3 SEMAFOROS ---

    unsigned int p_inodo_dir = 0;
    unsigned int p_inodo = 0;
    unsigned int pentrada = 0;

    if (!((permisos <= 7) && (permisos >= 0))) {
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, RED "Error: Mal formato de permisos(0-7).\n" RESET);
        return FALLO;
    }

    int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &pentrada, 1, permisos);
    if (error_buscarEntrada < 0) {
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        mostrar_error_buscar_entrada(error_buscarEntrada);
        return FALLO;
    }

    mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

    return EXITO;
}





/**
 * @brief Lista el contenido de un directorio, mostrando información básica o detallada de cada entrada.
 *
 * Esta función pertenece a la capa de directorios y permite listar las entradas de un directorio especificado por su ruta.
 * Internamente, utiliza la función buscar_entrada() para localizar el directorio y, posteriormente, lee todas sus entradas.
 * Según el valor del parámetro flag, la función puede mostrar solo los nombres de las entradas o información detallada
 * (tipo, permisos, mtime, tamEnBytesLog).
 *
 * Los posibles errores que puede devolver al usuario, a través de buscar_entrada() o leer_inodo(), son:
 * - Que el camino no sea válido.
 * - Que el inodo correspondiente no sea un directorio.
 * - Que no se tengan permisos de lectura sobre el directorio.
 * - Que no exista el archivo o directorio especificado.
 *
 * @param camino Ruta absoluta del directorio a listar.
 * @param buffer Buffer de salida donde se almacenará la información generada (debe estar inicializado por el llamador).
 * @param flag Si es 'l', muestra información detallada de cada entrada; en otro caso, solo los nombres.
 *
 * @return int
 * - Número de entradas listadas si la operación se realiza correctamente.
 * - FALLO (-1) si ocurre algún error (por ejemplo, permisos incorrectos, no es un directorio, etc.).
 */
int mi_dir(const char *camino, char *buffer, char flag) {
    struct inodo inodo;
    struct inodo inodoAuxiliar;
    unsigned int p_inododir = 0;
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;

    char tmp[50]; // Buffer temporal para almacenar la fecha y hora
    char tipoI[2]; // Buffer para almacenar el tipo de inodo ('d' o 'f')
    char tamaño[10]; // Buffer para almacenar el tamaño del inodo

    char bufferAuxiliarDatos[TAMBUFFER]; // Buffer auxiliar para construir la información de cada entrada
    int error_buscarEntrada = buscar_entrada(camino, &p_inododir, &p_inodo, &p_entrada, 0, 4);

    // Leer el inodo del directorio
    if (leer_inodo(p_inodo, &inodo) == FALLO) {
        fprintf(stderr, "mi_dir()-> error leer_inodo()");
        return FALLO;
    }

    // Comprobar si hubo errores al buscar la entrada
    if (error_buscarEntrada < 0) {
        mostrar_error_buscar_entrada(error_buscarEntrada);
        return FALLO;
    }

    // Si es un archivo, mostrar solo su información
    if (inodo.tipo == 'f') {
        memset(bufferAuxiliarDatos, '\0', TAMBUFFER);
        if (flag == 'l') {
            sprintf(tamaño, "%d", inodo.tamEnBytesLog);
            sprintf(tipoI, "%c", inodo.tipo);
            strcat(bufferAuxiliarDatos, tipoI);
            strcat(bufferAuxiliarDatos, "\t");
            // PERMISOS
            strcat(bufferAuxiliarDatos, (inodo.permisos & 4) ? "r" : "-");
            strcat(bufferAuxiliarDatos, (inodo.permisos & 2) ? "w" : "-");
            strcat(bufferAuxiliarDatos, (inodo.permisos & 1) ? "x" : "-");
            // Fecha de modificación (mtime)
            struct tm *tm;
            tm = localtime(&inodo.mtime);
            sprintf(tmp, "%d-%02d-%02d %02d:%02d:%02d", tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec);
            strcat(bufferAuxiliarDatos, "\t");
            strcat(bufferAuxiliarDatos, tmp);
            strcat(bufferAuxiliarDatos, "\t");
            // Tamaño del inodo
            strcat(bufferAuxiliarDatos, tamaño);
            strcat(bufferAuxiliarDatos, "\t");
        }
        // NOMBRE EN COLOR PARA ARCHIVO
        strcat(bufferAuxiliarDatos, LBLUE);

        // Obtener el nombre de la entrada
        struct entrada entradaArchivo;
        if (mi_read_f(p_inododir, &entradaArchivo, p_entrada * sizeof(struct entrada), sizeof(struct entrada)) < 0) {
            fprintf(stderr, "mi_dir()  --> No se ha podido leer la entrada del archivo\n");
            return FALLO;
        }
        strcat(bufferAuxiliarDatos, entradaArchivo.nombre); 

        strcat(bufferAuxiliarDatos, RESET);
        if (flag == 'l') {
            strcat(bufferAuxiliarDatos, "\n");
        } else {
            strcat(bufferAuxiliarDatos, "\t");
        }
        strcat(buffer, bufferAuxiliarDatos);
        return 1; // Solo una entrada
    }

    // Comprobar que el inodo es un directorio
    if (inodo.tipo != 'd') {
        mostrar_error_buscar_entrada(-8);
        return FALLO;
    }

    // Comprobar que el directorio tiene permisos de lectura
    if ((inodo.permisos & 4) != 4) {
        mostrar_error_buscar_entrada(-3);
        return FALLO;
    }

    // MEJORA: Usar un buffer para almacenar las entradas del directorio, así nos ahorramos accesos a disco
    int cant_entradas = inodo.tamEnBytesLog / sizeof(struct entrada); // Calcular el número de entradas en el directorio
    struct entrada bufferAyuda[cant_entradas]; // Buffer para almacenar las entradas del directorio
    if ((mi_read_f(p_inodo, &bufferAyuda, 0, sizeof(bufferAyuda)) < 0)){ // Leer las entradas del directorio
        return FALLO;
    }

    // Iteramos sobre cada entrada del directorio para formar el buffer de salida
    for (int i = 0; i < cant_entradas; i++) { 
        memset(bufferAuxiliarDatos, '\0', TAMBUFFER); // Limpiar el buffer auxiliar

        // Leer el inodo asociado a la entrada actual
        if (leer_inodo(bufferAyuda[i].ninodo, &inodoAuxiliar) < 0) {
            fprintf(stderr, "mi_dir()  --> No se ha podido leer el inodo asociado a la entrada \n");
            return FALLO;
        }

        // MEJORA: FLAG -L (DATOS EXTENDIDOS DEL INODO)
        if (flag == 'l') {
            sprintf(tamaño, "%d", inodoAuxiliar.tamEnBytesLog);
            sprintf(tipoI, "%c", inodoAuxiliar.tipo);
            strcat(bufferAuxiliarDatos, tipoI);
            strcat(bufferAuxiliarDatos, "\t");

            // PERMISOS
            if (inodoAuxiliar.permisos & 4) {
                strcat(bufferAuxiliarDatos, "r");
            } else{
                strcat(bufferAuxiliarDatos, "-");
            } 
            
            if (inodoAuxiliar.permisos & 2) {
                strcat(bufferAuxiliarDatos, "w");
            } else{
                strcat(bufferAuxiliarDatos, "-");
            }

            if (inodoAuxiliar.permisos & 1){
                strcat(bufferAuxiliarDatos, "x");
            }else{
                strcat(bufferAuxiliarDatos, "-");
            }

            // Fecha de modificación (mtime)
            struct tm *tm;
            tm = localtime(&inodoAuxiliar.mtime);
            sprintf(tmp, "%d-%02d-%02d %02d:%02d:%02d", tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec);
            strcat(bufferAuxiliarDatos, "\t");
            strcat(bufferAuxiliarDatos, tmp);
            strcat(bufferAuxiliarDatos, "\t");

            // Tamaño del inodo
            strcat(bufferAuxiliarDatos, tamaño);
            strcat(bufferAuxiliarDatos, "\t");
        }

        // MEJORA: NOMBRE EN COLORES SEGÚN SEA DIRECTORIO O NO
        // NOMBRE CON COLOR
        if (inodoAuxiliar.tipo == 'd') {
            strcat(bufferAuxiliarDatos, ORANGE);
            strcat(bufferAuxiliarDatos, bufferAyuda[i].nombre);
            strcat(bufferAuxiliarDatos, RESET);
        } else {
            strcat(bufferAuxiliarDatos, LBLUE);
            strcat(bufferAuxiliarDatos, bufferAyuda[i].nombre);
            strcat(bufferAuxiliarDatos, RESET);
        }

        if (flag == 'l') {
            strcat(bufferAuxiliarDatos, "\n");
        } else {
            strcat(bufferAuxiliarDatos, "\t");
        }

        strcat(buffer, bufferAuxiliarDatos);
    }

    return cant_entradas;
}




/**
 * @brief Cambia los permisos de un fichero o directorio especificado por su ruta.
 *
 * Esta función busca la entrada correspondiente a la ruta indicada mediante buscar_entrada(),
 * obteniendo así el inodo asociado. Si la entrada existe, llama a mi_chmod_f()
 * para modificar los permisos del inodo correspondiente.
 *
 * @param camino Ruta absoluta del fichero o directorio cuyos permisos se desean cambiar.
 * @param permisos Nuevo valor de permisos a asignar (valor entre 0 y 7).
 *
 * @return int
 * - EXITO (0) si la operación se realiza correctamente.
 * - Código de error negativo si ocurre algún error (por ejemplo, permisos incorrectos, no existe la entrada, etc.).
 */
int mi_chmod(const char *camino, unsigned char permisos) {
    unsigned int p_inodo_dir = 0;
    unsigned int p_inodo = 0;
    unsigned int pentrada = 0;

    int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &pentrada, 0, permisos);

    if (error_buscarEntrada < 0) {
        mostrar_error_buscar_entrada(error_buscarEntrada);
        return error_buscarEntrada;
    }

    return mi_chmod_f(p_inodo, permisos);
}



/**
 * @brief Obtiene la información del fichero o directorio especificado por su ruta.
 *
 * Esta función busca la entrada correspondiente a la ruta indicada mediante buscar_entrada(),
 * obteniendo así el inodo asociado. Si la entrada existe, llama a mi_stat_f()
 * para rellenar la estructura STAT con la información del inodo correspondiente.
 * Además, devuelve el número de inodo asociado a la ruta.
 *
 * @param camino Ruta absoluta del fichero o directorio del que se desea obtener información.
 * @param p_stat Puntero a una estructura STAT donde se almacenará la información obtenida.
 *
 * @return int
 * - Posición del inodo asociado a la ruta si la operación se realiza correctamente.
 * - FALLO (-1) si ocurre algún error (por ejemplo, permisos incorrectos, no existe la entrada, etc.).
 */
int mi_stat(const char *camino, struct STAT *p_stat) {
    unsigned int p_inodo_dir = 0;
    unsigned int p_inodo = 0;
    unsigned int pentrada = 0;

    int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &pentrada, 0, 4);
    if (error_buscarEntrada < 0) {
        mostrar_error_buscar_entrada(error_buscarEntrada);
        return FALLO;
    }

    if (mi_stat_f(p_inodo, p_stat) == FALLO) {
        fprintf(stderr, "mi_stat() -> Error ejecución de mi_stat_f()");
        return FALLO;
    }

    return p_inodo;
}




 /* ----------------------------------------
                  NIVEL 9
---------------------------------------- */

/**
 * @brief Escribe contenido en un fichero especificado por su ruta.
 *
 * Esta función pertenece a la capa de directorios y permite escribir datos en un fichero,
 * identificado por su ruta absoluta. Utiliza la función buscar_entrada() para localizar
 * el número de inodo correspondiente al fichero. Si la entrada existe, llama a mi_write_f()
 * para realizar la escritura en el inodo asociado.
 *
 * @param camino Ruta absoluta del fichero donde se desea escribir.
 * @param buf Puntero al buffer de datos que se desea escribir.
 * @param offset Desplazamiento (en bytes) desde el inicio del fichero donde comenzará la escritura.
 * @param nbytes Número de bytes a escribir desde el buffer.
 *
 * @return int
 * - Número de bytes escritos si la operación se realiza correctamente.
 * - FALLO (-1) si ocurre algún error (por ejemplo, si la entrada no existe o hay problemas de permisos).
 *
 * @note
 * VERSIÓN CON CACHÉ DE DIRECTORIOS
 * Hemos mejorado el rendimiento implementando una caché de directorios para evitar búsquedas
 * repetidas de la misma entrada, especialmente en operaciones consecutivas sobre el mismo fichero.
 */
int mi_write(const char *camino, const void *buf, unsigned int offset, unsigned int nbytes) {
    unsigned int p_inodo = 0;
    unsigned int p_inodo_dir = 0;
    unsigned int p_entrada = 0;
    #if (USARCACHE==2 || USARCACHE==3)
        int encontrado = -1; //Para las cachés FIFO y LRU
    #endif

    #if USARCACHE==2 // FIFO
    static int ultima_posicion = 0; 
    // Buscar en la caché
    for (int i = 0; i < CACHE_SIZE && encontrado == -1; i++) {
        if (strcmp(UltimasEntradas[i].camino, camino) == 0) {
            p_inodo = UltimasEntradas[i].p_inodo;
            encontrado = i;
            #if DEBUGLVL7CACHE
                fprintf(stderr, GRAY "[mi_write() → Utilizamos cache[%d]: %s]\n" RESET, i, camino);
            #endif
        }
    }
    
    // Si no está en la caché, buscarlo y actualizarla
    if (encontrado == -1) {
        int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4);
        if (error_buscarEntrada < 0) {
            mostrar_error_buscar_entrada(error_buscarEntrada);
            return FALLO; 
        }

        // Actualizar la caché (FIFO)
        strncpy(UltimasEntradas[ultima_posicion].camino, camino, sizeof(UltimasEntradas[ultima_posicion].camino) - 1);
        UltimasEntradas[ultima_posicion].camino[sizeof(UltimasEntradas[ultima_posicion].camino) - 1] = '\0';
        UltimasEntradas[ultima_posicion].p_inodo = p_inodo;
        
        #if DEBUGLVL7CACHE
            fprintf(stderr, GRAY "[mi_write() → Reemplazamos cache[%d]: %s]\n" RESET, ultima_posicion, camino);
        #endif
        
        ultima_posicion = (ultima_posicion + 1) % CACHE_SIZE; // Actualizar posición circular
    }
    
    #elif USARCACHE==3 // LRU
    // Buscar en la caché
    for (int i = 0; i < CACHE_SIZE && encontrado == -1; i++) {
        if (strcmp(UltimasEntradas[i].camino, camino) == 0) {
            p_inodo = UltimasEntradas[i].p_inodo;
            encontrado = i;
            
            // Actualizar timestamp de la consulta
            gettimeofday(&UltimasEntradas[i].ultima_consulta, NULL);
            
            #if DEBUGLVL7CACHE
                fprintf(stderr, GRAY "[mi_write() → Utilizamos cache[%d]: %s]\n" RESET, i, camino);
            #endif
        }
    }
    
    // Si no está en la caché, buscarlo y actualizarla
    if (encontrado == -1) {
        int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4);
        if (error_buscarEntrada < 0) {
            mostrar_error_buscar_entrada(error_buscarEntrada);
            return FALLO; 
        }

        // Buscar la entrada menos recientemente usada (LRU-Least Recently Used)
        int pos_lru = 0;
        struct timeval tiempo_mas_antiguo = UltimasEntradas[0].ultima_consulta;
        
        for (int i = 1; i < CACHE_SIZE; i++) {
            if ((UltimasEntradas[i].ultima_consulta.tv_sec < tiempo_mas_antiguo.tv_sec) || 
                (UltimasEntradas[i].ultima_consulta.tv_sec == tiempo_mas_antiguo.tv_sec && 
                 UltimasEntradas[i].ultima_consulta.tv_usec < tiempo_mas_antiguo.tv_usec)) {
                tiempo_mas_antiguo = UltimasEntradas[i].ultima_consulta;
                pos_lru = i;
            }
        }
        
        // Actualizar la caché (LRU)
        strncpy(UltimasEntradas[pos_lru].camino, camino, sizeof(UltimasEntradas[pos_lru].camino) - 1);
        UltimasEntradas[pos_lru].camino[sizeof(UltimasEntradas[pos_lru].camino) - 1] = '\0';
        UltimasEntradas[pos_lru].p_inodo = p_inodo;
        gettimeofday(&UltimasEntradas[pos_lru].ultima_consulta, NULL);
        
        #if DEBUGLVL7CACHE
            fprintf(stderr, GRAY "[mi_write() → Reemplazamos cache[%d]: %s]\n" RESET, pos_lru, camino);
        #endif
    }

    #elif USARCACHE==1
    // Caché de última L/E
    if (strcmp(UltimaEntradaEscritura.camino, camino) == 0) {   
        #if DEBUGLVL7CACHE
            fprintf(stderr, GRAY "[mi_write() → Utilizamos la caché de escritura en vez de llamar a buscar_entrada()]\n" RESET);
        #endif
        p_inodo = UltimaEntradaEscritura.p_inodo;
    } else {
        int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4);
        if (error_buscarEntrada < 0) {
            mostrar_error_buscar_entrada(error_buscarEntrada);
            return FALLO; 
        }
        // Actualizamos la caché
        strncpy(UltimaEntradaEscritura.camino, camino, sizeof(UltimaEntradaEscritura.camino) - 1);
        UltimaEntradaEscritura.camino[sizeof(UltimaEntradaEscritura.camino) - 1] = '\0';
        UltimaEntradaEscritura.p_inodo = p_inodo;
        #if DEBUGLVL7CACHE
            fprintf(stderr, GRAY "[mi_write() → Actualizamos la caché de escritura]\n" RESET);
        #endif
    }
    #else // USARCACHE==0, o opciones erróneas (> 3)
    // Sin caché: siempre buscar la entrada
    int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4);
    if (error_buscarEntrada < 0) {
        mostrar_error_buscar_entrada(error_buscarEntrada);
        return FALLO;
    }
    #endif

    return mi_write_f(p_inodo, buf, offset, nbytes);
}



/**
 * @brief Lee datos de un fichero especificado por su ruta.
 *
 * Esta función busca la entrada correspondiente a la ruta indicada mediante buscar_entrada(),
 * obteniendo así el número de inodo asociado. Si la entrada existe, llama a mi_read_f()
 * para leer hasta nbytes desde el offset especificado y copia los datos en el buffer buf.
 *
 * @param camino Ruta absoluta del fichero del que se desea leer.
 * @param buf Puntero al buffer donde se almacenarán los datos leídos.
 * @param offset Desplazamiento (en bytes) desde el inicio del fichero donde comenzará la lectura.
 * @param nbytes Número de bytes a leer y copiar en el buffer.
 *
 * @return int
 * - Número de bytes leídos si la operación se realiza correctamente.
 * - FALLO (-1) si ocurre algún error (por ejemplo, si la entrada no existe o hay problemas de permisos).
 * 
 * @note
 * VERSIÓN CON CACHÉ DE DIRECTORIOS
 * Hemos mejorado el rendimiento implementando una caché de directorios para evitar búsquedas
 * repetidas de la misma entrada, especialmente en operaciones consecutivas sobre el mismo fichero.
 */
int mi_read(const char *camino, void *buf, unsigned int offset, unsigned int nbytes) {
    unsigned int p_inodo = 0;
    unsigned int p_inodo_dir = 0;
    unsigned int p_entrada = 0;
    #if (USARCACHE==2 || USARCACHE==3)
        int encontrado = -1; //Para las cachés FIFO y LRU
    #endif

    #if USARCACHE==2 // FIFO
    static int ultima_posicion = 0; 
    // Buscar en la caché
    for (int i = 0; i < CACHE_SIZE && encontrado == -1; i++) {
        if (strcmp(UltimasEntradas[i].camino, camino) == 0) {
            p_inodo = UltimasEntradas[i].p_inodo;
            encontrado = i;
            #if DEBUGLVL7CACHE
                fprintf(stderr, MAGENTA "[mi_read() → Utilizamos cache[%d]: %s]\n" RESET, i, camino);
            #endif
        }
    }
    
    // Si no está en la caché, buscarlo y actualizarla
    if (encontrado == -1) {
        int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4);
        if (error_buscarEntrada < 0) {
            mostrar_error_buscar_entrada(error_buscarEntrada);
            return FALLO; 
        }

        // Actualizar la caché (FIFO)
        strncpy(UltimasEntradas[ultima_posicion].camino, camino, sizeof(UltimasEntradas[ultima_posicion].camino) - 1);
        UltimasEntradas[ultima_posicion].camino[sizeof(UltimasEntradas[ultima_posicion].camino) - 1] = '\0';
        UltimasEntradas[ultima_posicion].p_inodo = p_inodo;
        
        #if DEBUGLVL7CACHE
            fprintf(stderr, MAGENTA "[mi_read() → Reemplazamos cache[%d]: %s]\n" RESET, ultima_posicion, camino);
        #endif
        
        ultima_posicion = (ultima_posicion + 1) % CACHE_SIZE; // Actualizar posición circular
    }
    
    #elif USARCACHE==3 // LRU
    // Buscar en la caché
    for (int i = 0; i < CACHE_SIZE && encontrado == -1; i++) {
        if (strcmp(UltimasEntradas[i].camino, camino) == 0) {
            p_inodo = UltimasEntradas[i].p_inodo;
            encontrado = i;
            
            // Actualizar timestamp de la consulta
            gettimeofday(&UltimasEntradas[i].ultima_consulta, NULL);
            
            #if DEBUGLVL7CACHE
                fprintf(stderr, MAGENTA "[mi_read() → Utilizamos cache[%d]: %s]\n" RESET, i, camino);
            #endif
        }
    }
    
    // Si no está en la caché, buscarlo y actualizarla
    if (encontrado == -1) {
        int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4);
        if (error_buscarEntrada < 0) {
            mostrar_error_buscar_entrada(error_buscarEntrada);
            return FALLO; 
        }

        // Buscar la entrada menos recientemente usada (LRU-Least Recently Used)
        int pos_lru = 0;
        struct timeval tiempo_mas_antiguo = UltimasEntradas[0].ultima_consulta;
        
        for (int i = 1; i < CACHE_SIZE; i++) {
            if ((UltimasEntradas[i].ultima_consulta.tv_sec < tiempo_mas_antiguo.tv_sec) || 
                (UltimasEntradas[i].ultima_consulta.tv_sec == tiempo_mas_antiguo.tv_sec && 
                 UltimasEntradas[i].ultima_consulta.tv_usec < tiempo_mas_antiguo.tv_usec)) {
                tiempo_mas_antiguo = UltimasEntradas[i].ultima_consulta;
                pos_lru = i;
            }
        }
        
        // Actualizar la caché (LRU)
        strncpy(UltimasEntradas[pos_lru].camino, camino, sizeof(UltimasEntradas[pos_lru].camino) - 1);
        UltimasEntradas[pos_lru].camino[sizeof(UltimasEntradas[pos_lru].camino) - 1] = '\0';
        UltimasEntradas[pos_lru].p_inodo = p_inodo;
        gettimeofday(&UltimasEntradas[pos_lru].ultima_consulta, NULL);
        
        #if DEBUGLVL7CACHE
            fprintf(stderr, MAGENTA "[mi_read() → Reemplazamos cache[%d]: %s]\n" RESET, pos_lru, camino);
        #endif
    }

    #elif USARCACHE==1 // Caché de última L/E para lectura
    if (strcmp(UltimaEntradaLectura.camino, camino) == 0) {
        #if DEBUGLVL7CACHE
            fprintf(stderr, MAGENTA "[mi_read() → Utilizamos la caché de lectura en vez de llamar a buscar_entrada()]\n" RESET);
        #endif
        p_inodo = UltimaEntradaLectura.p_inodo;
    } else {
        int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4);
        if (error_buscarEntrada < 0) {
            mostrar_error_buscar_entrada(error_buscarEntrada);
            return FALLO;
        }
        strncpy(UltimaEntradaLectura.camino, camino, sizeof(UltimaEntradaLectura.camino) - 1);
        UltimaEntradaLectura.camino[sizeof(UltimaEntradaLectura.camino) - 1] = '\0';
        UltimaEntradaLectura.p_inodo = p_inodo;
        #if DEBUGLVL7CACHE
            fprintf(stderr, MAGENTA "[mi_read() → Actualizamos la caché de lectura]\n" RESET);
        #endif
    }
    
    #else // USARCACHE==0, o opciones erróneas (> 3)
    // Sin caché: siempre buscar la entrada
    int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4);
    if (error_buscarEntrada < 0) {
        mostrar_error_buscar_entrada(error_buscarEntrada);
        return FALLO;
    }
    #endif

    int leidos = mi_read_f(p_inodo, buf, offset, nbytes);
    if (leidos == FALLO) {
        fprintf(stderr, "mi_read()-> error mi_read_f()");
        return FALLO;
    }
    return leidos;
}




 /* ----------------------------------------
                  NIVEL 10
---------------------------------------- */

/**
 * @brief Crea un enlace (link) de una entrada de directorio a un inodo ya existente.
 *
 * Esta función crea un enlace de la entrada de directorio especificada por camino2 al inodo
 * asociado a la entrada de directorio especificada por camino1. Ambos caminos deben referirse a ficheros.
 * Primero, se comprueba que la entrada camino1 exista y se obtiene su número de inodo (p_inodo1) mediante buscar_entrada()
 * en modo consulta (reservar=0). Después, se crea la entrada camino2 mediante buscar_entrada() en modo escritura (reservar=1)
 * y permisos 6, comprobando que no exista previamente. Si la creación es correcta, se modifica la entrada de camino2 para
 * que apunte al mismo inodo que camino1, se libera el inodo creado para camino2, y se incrementa el contador de enlaces
 * (nlinks) del inodo original, actualizando su ctime.
 *
 * @param camino1 Ruta absoluta del fichero existente al que se quiere enlazar (debe existir).
 * @param camino2 Ruta absoluta de la nueva entrada de directorio que se creará como enlace (no debe existir).
 *
 * @return int
 * - EXITO (0) si la operación se realiza correctamente.
 * - FALLO (-1) si ocurre algún error (por ejemplo, si alguna entrada no es válida, permisos insuficientes, etc.).
 */
int mi_link(const char *camino1, const char *camino2) {

    mi_waitSem(); // --- ENTREGA3 SEMAFOROS ---

    unsigned int p_inodo1_dir = 0;
    unsigned int p_inodo1 = 0;
    unsigned int p_entrada1 = 0;
    struct entrada entrada;
    struct inodo inodo;
    unsigned int p_inodo2_dir = 0;
    unsigned int p_inodo2 = 0;
    unsigned int p_entrada2 = 0;

    int error_buscarEntrada1 = buscar_entrada(camino1, &p_inodo1_dir, &p_inodo1, &p_entrada1, 0, 4);
    if (error_buscarEntrada1 < 0){
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        mostrar_error_buscar_entrada(error_buscarEntrada1);
        return FALLO;
    }

    int error_buscarEntrada2 = buscar_entrada(camino2, &p_inodo2_dir, &p_inodo2, &p_entrada2, 1, 6);
    if (error_buscarEntrada2 < 0){
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        mostrar_error_buscar_entrada(error_buscarEntrada2);
        return FALLO;
    }

    // leer entrada
    if (mi_read_f(p_inodo2_dir, &entrada, p_entrada2 * sizeof(struct entrada), sizeof(struct entrada)) < 0){
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, "mi_link()-> Error leer entrada");
        return FALLO;
    }

    //cambiamos el numero de inodo de la entrada al numero de inodo de la primera ruta
    //con el objetivo de que tengamos dos entradas que tenegan el numero de inodo igual
    entrada.ninodo = p_inodo1;
    
    // escribir entrada
    if (mi_write_f(p_inodo2_dir, &entrada, p_entrada2 * sizeof(struct entrada), sizeof(struct entrada)) < 0){
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, "mi_link()-> Error escribir entrada");
        return FALLO;
    }

    if (liberar_inodo(p_inodo2) < 0){
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, "mi_link()-> Error al liberar inodo");
        return FALLO;
    }

    if (leer_inodo(p_inodo1, &inodo) < 0){
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, "mi_link()-> Error al leer inodo");
        return FALLO;
    }

    inodo.nlinks = inodo.nlinks + 1;
    inodo.ctime = time(NULL);
    escribir_inodo(p_inodo1, &inodo);

    mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

    return EXITO;
}



/**
 * @brief Elimina una entrada de directorio y gestiona la liberación del inodo si es necesario.
 *
 * Esta función elimina la entrada de directorio especificada por su ruta. Si la entrada corresponde a un fichero o directorio,
 * decrementa el número de enlaces (nlinks) del inodo asociado. Si tras la eliminación no quedan enlaces (nlinks=0), libera el inodo
 * y todo su contenido. Si la entrada corresponde a un directorio no vacío, la operación no se realiza y se devuelve error.
 * 
 * El procedimiento es:
 * - Comprobar que la entrada existe y obtener su número de entrada (p_entrada) y de inodo (p_inodo) mediante buscar_entrada().
 * - Leer el inodo correspondiente. Si es un directorio y no está vacío, no se puede borrar.
 * - Leer el inodo del directorio padre (p_inodo_dir) y calcular el número de entradas.
 * - Si la entrada a eliminar no es la última, copiar la última entrada en la posición de la que se va a eliminar.
 * - Truncar el inodo del directorio padre para eliminar la última entrada.
 * - Decrementar el número de enlaces del inodo eliminado. Si nlinks=0, liberar el inodo; si no, actualizar su ctime.
 *
 * @param camino Ruta absoluta de la entrada de directorio a eliminar.
 *
 * @return int
 * - EXITO (0) si la operación se realiza correctamente.
 * - FALLO (-1) si ocurre algún error (por ejemplo, si la entrada no existe, el directorio no está vacío, etc.).
 */
int mi_unlink(const char *camino) {

    mi_waitSem(); // --- ENTREGA3 SEMAFOROS ---

    unsigned int p_inodo = 0;
    unsigned int p_inodo_dir = 0;
    unsigned int p_entrada = 0;
    int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4);
    // comprobar que la entrada camino exista y obtener su nº de entrada (p_entrada), mediante la función buscar_entrada().
    if (error_buscarEntrada < 0){
        mostrar_error_buscar_entrada(error_buscarEntrada);

        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        return FALLO;
    }

    struct inodo inodo;
    struct inodo inodo_dir;
    struct entrada entrada;
    if (leer_inodo(p_inodo, &inodo) == FALLO){ // Leer el inodo del archivo a borrar
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        return FALLO;
    } 
    
    if ((inodo.tipo == 'd') && (inodo.tamEnBytesLog > 0)){
        fprintf(stderr, RED "Error: El directorio %s no está vacío\n" RESET, camino);

        // --- ENTREGA3 SEMAFOROS ---
        mi_signalSem(); // Verificar si el inodo es un directorio no vacío
        // --- --- ---

        return FALLO;   // Si se trata de un directorio  y no está vacío (inodo.tamEnBytesLog > 0) entonces no se puede borrar y salimos de la función.
    }

    if (leer_inodo(p_inodo_dir, &inodo_dir) == FALLO){
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        return FALLO;
    }
    // ELIMINAR LA ENTRADA
    // Leemos el inodo asociado al directorio que contiene la entrada que queremos
    // eliminar, p_inodo_dir
    leer_inodo(p_inodo_dir, &inodo_dir);
    int cant_entradas_inodo = inodo_dir.tamEnBytesLog / sizeof(struct entrada);

    if (p_entrada != (cant_entradas_inodo - 1) && (cant_entradas_inodo > 1)){
        // si no es la última entrada, entonces tenemos que leer la última
        // y colocarla en la posición de la entrada que queremos eliminar (p_entrada),
        // y después ya podemos truncar el inodo como en el caso de que sea la última
        if (mi_read_f(p_inodo_dir, &entrada, inodo_dir.tamEnBytesLog - sizeof(struct entrada), sizeof(struct entrada)) < 0){
            mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

            return FALLO;
        }

        if (mi_write_f(p_inodo_dir, &entrada, p_entrada * sizeof(struct entrada), sizeof(struct entrada)) < 0){
            mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

            return FALLO;
        }
    }
    mi_truncar_f(p_inodo_dir, inodo_dir.tamEnBytesLog - sizeof(struct entrada)); // borramos la entrada

    inodo.nlinks--; // Decrementar el número de enlaces del inodo
    if (inodo.nlinks == 0) { // Si no quedan enlaces, liberar el inodo
        if (liberar_inodo(p_inodo) < 0){
            mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

            return FALLO;
        }
    }

    else {
        inodo.ctime = time(NULL); // Actualizar ctime
        if (escribir_inodo(p_inodo, &inodo) < 0) { // Escribir el inodo modificado
            mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

            return FALLO;
        }
    }

    mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

    return EXITO;
}




/* -------------------------------------------------------------
                  OTRAS FUNCIONES ADICIONALES
------------------------------------------------------------- */

/**
 * @brief Cambia el nombre de un fichero o directorio especificado.
 *
 * @param camino Ruta completa del directorio o fichero.
 *
 * @return int EXITO (0) si la operación se realiza correctamente.
 */
int mi_renombrar(const char *camino, const char *nuevoNombre) {
    unsigned int p_inodo_dir = 0;
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;
    struct entrada entrada;
    struct inodo inodo;
    char inicial[TAMNOMBRE];
    char final[TAMNOMBRE * PROFUNDIDAD];
    char tipo;

    // 1. Buscar la entrada para obtener el inodo y la posición de la entrada
    int error = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 0);
    if (error < 0) {
        mostrar_error_buscar_entrada(error);
        return FALLO;
    }

    // 2. Leer la entrada del directorio padre
    if (mi_read_f(p_inodo_dir, &entrada, p_entrada * sizeof(struct entrada), sizeof(struct entrada)) < 0) {
        fprintf(stderr, "mi_renombrar() -> Error al leer la entrada\n");
        return FALLO;
    }

    extraer_camino(camino, inicial, final, &tipo);

    char rutaPadre[strlen(camino) + 1];
    strcpy(rutaPadre, camino);
    char *ultBarra = strrchr(rutaPadre, '/');
    if (ultBarra != NULL && ultBarra != rutaPadre) {
        *ultBarra = '\0'; // Terminar la cadena en la última barra
    } else {    
        strcpy(rutaPadre, "/"); 
    }

    // Construir el nuevo camino para comprobar si ya existe
    char nuevoCamino[strlen(rutaPadre) + strlen(nuevoNombre) + 3];
    if (rutaPadre[strlen(rutaPadre) - 1] == '/') {
        sprintf(nuevoCamino, "%s%s", rutaPadre, nuevoNombre);
    } else {
        sprintf(nuevoCamino, "%s/%s", rutaPadre, nuevoNombre);
    }
    // Si es directorio, añadir barra final
    if (entrada.ninodo == p_inodo) {
        if (tipo == 'd' && nuevoCamino[strlen(nuevoCamino) - 1] != '/') {
            strcat(nuevoCamino, "/");
        }
    }

    // Comprobar si ya existe una entrada con ese nombre
    unsigned int tmp_inodo_dir = 0, tmp_inodo = 0, tmp_entrada = 0;
    int existe = buscar_entrada(nuevoCamino, &tmp_inodo_dir, &tmp_inodo, &tmp_entrada, 0, 0);
    if (existe == 0) {
        fprintf(stderr, RED "Error: Ya existe una entrada con ese nombre en el directorio.\n" RESET);
        return FALLO;
    }

    // 4. Cambiar el nombre en la entrada
    memset(entrada.nombre, 0, sizeof(entrada.nombre));
    strncpy(entrada.nombre, nuevoNombre, sizeof(entrada.nombre) - 1);

    // 5. Escribir la entrada modificada en el directorio padre
    if (mi_write_f(p_inodo_dir, &entrada, p_entrada * sizeof(struct entrada), sizeof(struct entrada)) < 0) {
        fprintf(stderr, "mi_renombrar() -> Error al escribir la entrada modificada\n");
        return FALLO;
    }

    // 6. Actualizar el ctime del inodo
    if (leer_inodo(p_inodo, &inodo) == 0) {
        inodo.ctime = time(NULL);
        escribir_inodo(p_inodo, &inodo);
    }

    return EXITO;
}


/**
 * @brief Elimina recursivamente un directorio y todo su contenido.
 *
 * @param camino Ruta absoluta del directorio a eliminar recursivamente.
 * @return int EXITO (0) si todo se elimina correctamente, FALLO (-1) si ocurre algún error.
 */
int mi_unlink_recursivo(const char *camino) {
    unsigned int p_inodo_dir = 0, p_inodo = 0, p_entrada = 0;
    struct inodo inodo;
    int error = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4);
    if (error < 0) {
        mostrar_error_buscar_entrada(error);
        return FALLO;
    }
    if (leer_inodo(p_inodo, &inodo) == FALLO) {
        return FALLO;
    }

    // Si es un archivo, simplemente lo eliminamos
    if (inodo.tipo == 'f') {
        return mi_unlink(camino);
    }

    // Si es un directorio, eliminamos su contenido recursivamente
    int num_entradas = inodo.tamEnBytesLog / sizeof(struct entrada);
    if (num_entradas > 0) {
        struct entrada entradas[num_entradas];
        if (mi_read_f(p_inodo, entradas, 0, sizeof(entradas)) < 0) {
            return FALLO;
        }
        for (int i = 0; i < num_entradas; i++) {
            // Construir la ruta completa de la entrada
            char ruta_hija[strlen(camino) + strlen(entradas[i].nombre) + 2];
            strcpy(ruta_hija, camino);

            if (ruta_hija[strlen(ruta_hija) - 1] != '/') {
                strcat(ruta_hija, "/");
            }
            strcat(ruta_hija, entradas[i].nombre);

            // Si la entrada es un directorio, añadir barra final
            struct inodo inodo_hijo;
            if (leer_inodo(entradas[i].ninodo, &inodo_hijo) == FALLO) {
                return FALLO;
            }
            if (inodo_hijo.tipo == 'd' && ruta_hija[strlen(ruta_hija) - 1] != '/') {
                strcat(ruta_hija, "/");
            }

            // Llamada recursiva
            if (mi_unlink_recursivo(ruta_hija) == FALLO) {
                return FALLO;
            }
        }
    }

    // Ahora el directorio está vacío, lo eliminamos
    return mi_unlink(camino);
}


/**
 * @brief Elimina la entrada de un directorio sin comprobar si está vacío ni liberar el inodo si quedan enlaces. Fuynción helper para mi_mover() 
 *
 * @param camino Ruta absoluta del directorio a eliminar recursivamente.
 * @return int EXITO (0) si hace """unlink""""
 */
int mi_unlink_entrada(const char *camino) {
    unsigned int p_inodo = 0;
    unsigned int p_inodo_dir = 0;
    unsigned int p_entrada = 0;
    int error_buscarEntrada = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4);
    if (error_buscarEntrada < 0){
        mostrar_error_buscar_entrada(error_buscarEntrada);
        return FALLO;
    }

    struct inodo inodo_dir;
    struct entrada entrada;
    if (leer_inodo(p_inodo_dir, &inodo_dir) == FALLO){
        return FALLO;
    }
    int cant_entradas_inodo = inodo_dir.tamEnBytesLog / sizeof(struct entrada);

    if (p_entrada != (cant_entradas_inodo - 1) && (cant_entradas_inodo > 1)){
        if (mi_read_f(p_inodo_dir, &entrada, inodo_dir.tamEnBytesLog - sizeof(struct entrada), sizeof(struct entrada)) < 0){
            return FALLO;
        }
        if (mi_write_f(p_inodo_dir, &entrada, p_entrada * sizeof(struct entrada), sizeof(struct entrada)) < 0){
            return FALLO;
        }
    }
    mi_truncar_f(p_inodo_dir, inodo_dir.tamEnBytesLog - sizeof(struct entrada));
    return EXITO;
}



/**
 * @brief Mueve un archivo o directorio a otro directorio destino.
 *
 * @param camino_origen Ruta absoluta del archivo o directorio a mover.
 * @param camino_destino Ruta absoluta del directorio destino.
 * @return int EXITO (0) si la operación se realiza correctamente, FALLO (-1) si ocurre algún error.
 */
int mi_mover(const char *camino_origen, const char *camino_destino) {
    unsigned int p_inodo_dir_origen = 0, p_inodo_origen = 0, p_entrada_origen = 0;
    struct entrada entrada_origen;
    struct inodo inodo_origen;

    // 1. Buscar la entrada de origen
    int error = buscar_entrada(camino_origen, &p_inodo_dir_origen, &p_inodo_origen, &p_entrada_origen, 0, 0);
    if (error < 0) {
        mostrar_error_buscar_entrada(error);
        return FALLO;
    }

    // 2. Leer la entrada de origen
    if (mi_read_f(p_inodo_dir_origen, &entrada_origen, p_entrada_origen * sizeof(struct entrada), sizeof(struct entrada)) < 0) {
        fprintf(stderr, "mi_mover() -> Error al leer la entrada de origen\n");
        return FALLO;
    }

    // 3. Construir la ruta completa de destino usando el nombre de la entrada original
    char nuevo_camino[strlen(camino_destino) + strlen(entrada_origen.nombre) + 3];
    strcpy(nuevo_camino, camino_destino);
    if (nuevo_camino[strlen(nuevo_camino) - 1] != '/') {
        strcat(nuevo_camino, "/");
    }
    strcat(nuevo_camino, entrada_origen.nombre);

    // 4. Comprobar que no exista ya una entrada con el mismo nombre en el destino
    unsigned int tmp_dir = 0, tmp_ino = 0, tmp_ent = 0;
    if (buscar_entrada(nuevo_camino, &tmp_dir, &tmp_ino, &tmp_ent, 0, 0) == 0) {
        fprintf(stderr, RED "Error: Ya existe una entrada con ese nombre en el directorio destino.\n" RESET);
        return FALLO;
    }

    // 5. Buscar el inodo del directorio destino
    unsigned int p_inodo_dir_destino = 0, p_inodo_destino = 0, p_entrada_destino = 0;
    int error_dest = buscar_entrada(camino_destino, &p_inodo_dir_destino, &p_inodo_destino, &p_entrada_destino, 0, 4);
    if (error_dest < 0) {
        mostrar_error_buscar_entrada(error_dest);
        return FALLO;
    }

    // 6. Escribir la nueva entrada en el directorio destino (al final)
    struct inodo inodo_destino;
    if (leer_inodo(p_inodo_destino, &inodo_destino) < 0) {
        fprintf(stderr, "mi_mover() -> Error al leer el inodo destino\n");
        return FALLO;
    }
    int num_entradas_dest = inodo_destino.tamEnBytesLog / sizeof(struct entrada);
    struct entrada nueva_entrada = entrada_origen;
    if (mi_write_f(p_inodo_destino, &nueva_entrada, num_entradas_dest * sizeof(struct entrada), sizeof(struct entrada)) < 0) {
        fprintf(stderr, "mi_mover() -> Error al crear la entrada en el destino\n");
        return FALLO;
    }

    // 7. Aumentar el número de enlaces del inodo antes de eliminar la original
    if (leer_inodo(entrada_origen.ninodo, &inodo_origen) < 0) {
        fprintf(stderr, "mi_mover() -> Error al leer el inodo origen\n");
        return FALLO;
    }
    inodo_origen.nlinks++;
    inodo_origen.ctime = time(NULL);
    if (escribir_inodo(entrada_origen.ninodo, &inodo_origen) < 0) {
        fprintf(stderr, "mi_mover() -> Error al actualizar el inodo origen\n");
        return FALLO;
    }

    // 8. Eliminar la entrada original del directorio origen
    if (inodo_origen.tipo == 'd') {
        // Si es directorio, eliminar solo la entrada, no comprobamos si está vacío
        if (mi_unlink_entrada(camino_origen) < 0) {
            fprintf(stderr, "mi_mover() -> Error al eliminar la entrada original (directorio)\n");
            return FALLO;
        }
    } else {
        // Si es archivo, usar mi_unlink normal
        if (mi_unlink(camino_origen) < 0) {
            fprintf(stderr, "mi_mover() -> Error al eliminar la entrada original\n");
            return FALLO;
        }
    }

    return EXITO;
    
}

/**
 * @brief Copia un archivo a un directorio destino.
 *
 * @param camino_origen Ruta absoluta del archivo a copiar.
 * @param camino_destino Ruta absoluta del directorio destino donde se copiará.
 * @return int EXITO (0) si la operación se realiza correctamente, FALLO (-1) si ocurre algún error.
 */
int mi_cp_f(const char *camino_origen, const char *camino_destino) {
    unsigned int p_inodo_dir_origen = 0, p_inodo_origen = 0, p_entrada_origen = 0;
    struct entrada entrada_origen;
    struct inodo inodo_origen;

    // 1. Buscar la entrada de origen
    int error = buscar_entrada(camino_origen, &p_inodo_dir_origen, &p_inodo_origen, &p_entrada_origen, 0, 0);
    if (error < 0) {
        mostrar_error_buscar_entrada(error);
        return FALLO;
    }

    // 2. Leer el inodo de origen y comprobar que es un fichero
    if (leer_inodo(p_inodo_origen, &inodo_origen) == FALLO) {
        fprintf(stderr, "mi_cp_f() -> Error al leer el inodo de origen\n");
        return FALLO;
    }
    if (inodo_origen.tipo != 'f') {
        fprintf(stderr, RED "Error: Solo se pueden copiar ficheros.\n" RESET);
        return FALLO;
    }

    // 3. Leer la entrada de origen para obtener el nombre
    if (mi_read_f(p_inodo_dir_origen, &entrada_origen, p_entrada_origen * sizeof(struct entrada), sizeof(struct entrada)) < 0) {
        fprintf(stderr, "mi_cp_f() -> Error al leer la entrada de origen\n");
        return FALLO;
    }

    // 4. Construir la ruta destino: camino_destino + nombre del archivo
    char ruta_destino[strlen(camino_destino) + strlen(entrada_origen.nombre) + 3];
    strcpy(ruta_destino, camino_destino);
    if (ruta_destino[strlen(ruta_destino) - 1] != '/') {
        strcat(ruta_destino, "/");
    }
    strcat(ruta_destino, entrada_origen.nombre);

    // 5. Comprobar que no exista ya una entrada con ese nombre en el destino
    unsigned int tmp_dir = 0, tmp_ino = 0, tmp_ent = 0;
    if (buscar_entrada(ruta_destino, &tmp_dir, &tmp_ino, &tmp_ent, 0, 0) == 0) {
        fprintf(stderr, RED "Error: Ya existe un fichero con ese nombre en el directorio destino.\n" RESET);
        return FALLO;
    }

    // 6. Crear el fichero destino con los mismos permisos que el origen
    if (mi_creat(ruta_destino, inodo_origen.permisos) < 0) {
        fprintf(stderr, "mi_cp_f() -> Error al crear el fichero destino\n");
        return FALLO;
    }

    // 7. Buscar el inodo del fichero destino
    unsigned int p_inodo_dir_destino = 0, p_inodo_destino = 0, p_entrada_destino = 0;
    if (buscar_entrada(ruta_destino, &p_inodo_dir_destino, &p_inodo_destino, &p_entrada_destino, 0, 0) < 0) {
        fprintf(stderr, "mi_cp_f() -> Error al localizar el inodo destino\n");
        return FALLO;
    }

    // 8. Copiar SOLO los bloques realmente ocupados
    unsigned char buffer[BLOCKSIZE];
    int num_bloques = (inodo_origen.tamEnBytesLog + BLOCKSIZE - 1) / BLOCKSIZE;
    int bytes_restantes = inodo_origen.tamEnBytesLog;

    for (int i = 0; i < num_bloques; i++) {
        // Comprobar si el bloque lógico i está realmente asignado
        int bfisico = traducir_bloque_inodo(p_inodo_origen, i, 0); // 0 = no reservar
        if (bfisico > 0) {
            int bytes_a_leer = (bytes_restantes > BLOCKSIZE) ? BLOCKSIZE : bytes_restantes;
            int leidos = mi_read(camino_origen, buffer, i * BLOCKSIZE, bytes_a_leer);
            if (leidos < 0) {
                fprintf(stderr, "mi_cp_f() -> Error al leer bloque %d del origen\n", i);
                return FALLO;
            }
            if (mi_write(ruta_destino, buffer, i * BLOCKSIZE, leidos) < 0) {
                fprintf(stderr, "mi_cp_f() -> Error al escribir bloque %d en el destino\n", i);
                return FALLO;
            }
        }
        bytes_restantes -= BLOCKSIZE;
    }

    // 9. Ajustar el tamaño lógico del destino para que coincida con el origen
    struct inodo inodo_destino;
    if (leer_inodo(p_inodo_destino, &inodo_destino) == FALLO) {
        fprintf(stderr, "mi_cp_f() -> Error al leer el inodo destino\n");
        return FALLO;
    }
    if (inodo_destino.tamEnBytesLog != inodo_origen.tamEnBytesLog) {
        if (mi_truncar_f(p_inodo_destino, inodo_origen.tamEnBytesLog) < 0) {
            fprintf(stderr, "mi_cp_f() -> Error al ajustar el tamaño lógico del destino\n");
            return FALLO;
        }
    }

    // 10. Comprobar que el número de bloques ocupados coincide
    if (leer_inodo(p_inodo_destino, &inodo_destino) == FALLO) {
        fprintf(stderr, "mi_cp_f() -> Error al leer el inodo destino (final)\n");
        return FALLO;
    }
    if (inodo_destino.numBloquesOcupados != inodo_origen.numBloquesOcupados) {
        fprintf(stderr, RED "Error: El número de bloques ocupados no coincide tras la copia (%d vs %d)\n" RESET,
                inodo_destino.numBloquesOcupados, inodo_origen.numBloquesOcupados);
        return FALLO;
    }

    return EXITO;
}



/**
 * @brief Copia recursivamente un fichero o directorio a un destino.
 *
 * Si el origen es un fichero, llama a mi_cp_f(). Si es un directorio, crea el directorio destino
 * (con los mismos permisos) y recorre recursivamente su contenido, copiando ficheros y subdirectorios.
 *
 * @param camino_origen Ruta absoluta del fichero/directorio origen.
 * @param camino_destino Ruta absoluta del directorio destino (debe existir).
 * @return int EXITO (0) si la operación se realiza correctamente, FALLO (-1) si ocurre algún error.
 */
int mi_cp(const char *camino_origen, const char *camino_destino) {
    unsigned int p_inodo_dir_origen = 0, p_inodo_origen = 0, p_entrada_origen = 0;
    struct entrada entrada_origen;
    struct inodo inodo_origen;

    // 1. Buscar la entrada de origen
    int error = buscar_entrada(camino_origen, &p_inodo_dir_origen, &p_inodo_origen, &p_entrada_origen, 0, 0);
    if (error < 0) {
        mostrar_error_buscar_entrada(error);
        return FALLO;
    }

    // 2. Leer el inodo de origen
    if (leer_inodo(p_inodo_origen, &inodo_origen) == FALLO) {
        fprintf(stderr, "mi_cp() -> Error al leer el inodo de origen\n");
        return FALLO;
    }

    // 3. Si es un fichero, usar mi_cp_f directamente
    if (inodo_origen.tipo == 'f') {
        return mi_cp_f(camino_origen, camino_destino);
    }

    // 4. Si es un directorio, copiar recursivamente
    // Leer la entrada de origen para obtener el nombre
    if (mi_read_f(p_inodo_dir_origen, &entrada_origen, p_entrada_origen * sizeof(struct entrada), sizeof(struct entrada)) < 0) {
        fprintf(stderr, "mi_cp() -> Error al leer la entrada de origen\n");
        return FALLO;
    }

    // Construir la ruta destino: camino_destino + nombre del directorio
    char ruta_destino[strlen(camino_destino) + strlen(entrada_origen.nombre) + 3];
    strcpy(ruta_destino, camino_destino);
    if (ruta_destino[strlen(ruta_destino) - 1] != '/') {
        strcat(ruta_destino, "/");
    }
    strcat(ruta_destino, entrada_origen.nombre);
    if (ruta_destino[strlen(ruta_destino) - 1] != '/') {
        strcat(ruta_destino, "/");
    }

    // Comprobar si ya existe el directorio destino
    unsigned int tmp_dir = 0, tmp_ino = 0, tmp_ent = 0;
    int existe = buscar_entrada(ruta_destino, &tmp_dir, &tmp_ino, &tmp_ent, 0, 0);
    if (existe == 0) {
        fprintf(stderr, RED "Error: Ya existe un directorio con ese nombre en el destino.\n" RESET);
        return FALLO;
    }

    // Crear el directorio destino con los mismos permisos
    if (mi_creat(ruta_destino, inodo_origen.permisos) < 0) {
        fprintf(stderr, "mi_cp() -> Error al crear el directorio destino\n");
        return FALLO;
    }

    // Leer el inodo del directorio origen para obtener sus entradas
    int num_entradas = inodo_origen.tamEnBytesLog / sizeof(struct entrada);
    if (num_entradas == 0) return EXITO; // Directorio vacío

    struct entrada entradas[num_entradas];
    if (mi_read_f(p_inodo_origen, entradas, 0, sizeof(entradas)) < 0) {
        fprintf(stderr, "mi_cp() -> Error al leer las entradas del directorio origen\n");
        return FALLO;
    }

    // Recorrer cada entrada y copiar recursivamente
    for (int i = 0; i < num_entradas; i++) {
        // Construir la ruta completa de la entrada origen
        char ruta_hija_origen[strlen(camino_origen) + strlen(entradas[i].nombre) + 3];
        strcpy(ruta_hija_origen, camino_origen);
        if (ruta_hija_origen[strlen(ruta_hija_origen) - 1] != '/') {
            strcat(ruta_hija_origen, "/");
        }
        strcat(ruta_hija_origen, entradas[i].nombre);

        // Si la entrada es un directorio, añadir barra final
        struct inodo inodo_hijo;
        if (leer_inodo(entradas[i].ninodo, &inodo_hijo) == FALLO) {
            fprintf(stderr, "mi_cp() -> Error al leer el inodo hijo\n");
            return FALLO;
        }
        if (inodo_hijo.tipo == 'd' && ruta_hija_origen[strlen(ruta_hija_origen) - 1] != '/') {
            strcat(ruta_hija_origen, "/");
        }

        // Llamada recursiva para copiar fichero o subdirectorio
        if (mi_cp(ruta_hija_origen, ruta_destino) == FALLO) {
            return FALLO;
        }
    }

    return EXITO;
}