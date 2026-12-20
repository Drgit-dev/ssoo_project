#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "headers.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombreantiguo, char *nombrenuevo);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
             EXT_DATOS *memdatos, char *nombre);
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre, FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino, FILE *fich);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

static int inodo_libre(EXT_BYTE_MAPS *bm, int i)
{
    return bm->bmap_inodos[i] == 0;
}

static int bloque_libre(EXT_BYTE_MAPS *bm, int b)
{
    return bm->bmap_bloques[b] == 0;
}

static int primer_inodo_libre(EXT_BYTE_MAPS *bm)
{
    for (int i = 2; i < MAX_INODOS; i++)
        if (bm->bmap_inodos[i] == 0)
            return i;
    return -1;
}

static int primer_bloque_libre(EXT_BYTE_MAPS *bm)
{
    for (int b = PRIM_BLOQUE_DATOS; b < MAX_BLOQUES_PARTICION; b++)
        if (bm->bmap_bloques[b] == 0)
            return b;
    return -1;
}

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps)
{
    printf("Inodos: ");
    for (int i = 0; i < MAX_INODOS; i++)
        printf("%d", ext_bytemaps->bmap_inodos[i]);
    printf("\nBloques: ");
    for (int b = 0; b < MAX_BLOQUES_PARTICION; b++)
        printf("%d", ext_bytemaps->bmap_bloques[b]);
    printf("\n");
}

int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2)
{
    char buf[LONGITUD_COMANDO];
    strncpy(buf, strcomando, LONGITUD_COMANDO - 1);
    buf[LONGITUD_COMANDO - 1] = '\0';

    size_t len = strlen(buf);
    while (len > 0 && (buf[len-1] == '\n' || buf[len-1] == '\r'))
        buf[--len] = '\0';

    orden[0] = argumento1[0] = argumento2[0] = '\0';

    char *tok = strtok(buf, " \t");
    if (!tok) return -1;
    strncpy(orden, tok, LONGITUD_COMANDO - 1);

    tok = strtok(NULL, " \t");
    if (tok) strncpy(argumento1, tok, LONGITUD_COMANDO - 1);

    tok = strtok(NULL, " \t");
    if (tok) strncpy(argumento2, tok, LONGITUD_COMANDO - 1);

    if (strcmp(orden, "dir") == 0 ||
        strcmp(orden, "bytemaps") == 0 ||
        strcmp(orden, "info") == 0 ||
        strcmp(orden, "salir") == 0)
        return 0;

    if (strcmp(orden, "rename") == 0) {
        if (argumento1[0] == '\0' || argumento2[0] == '\0') return -1;
        return 0;
    }
    if (strcmp(orden, "remove") == 0 ||
        strcmp(orden, "print") == 0) {
        if (argumento1[0] == '\0') return -1;
        return 0;
    }
    if (strcmp(orden, "copy") == 0) {
        if (argumento1[0] == '\0' || argumento2[0] == '\0') return -1;
        return 0;
    }

    return -1;
}

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup)
{
    printf("Inodos: %u\n", psup->s_inodes_count);
    printf("Bloques: %u\n", psup->s_blocks_count);
    printf("Inodos libres: %u\n", psup->s_free_inodes_count);
    printf("Bloques libres: %u\n", psup->s_free_blocks_count);
    printf("Primer bloque de datos: %u\n", psup->s_first_data_block);
    printf("Tamaño de bloque: %u\n", psup->s_block_size);
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre)
{
    for (int i = 0; i < MAX_FICHEROS; i++) {
        if (directorio[i].dir_inodo != NULL_INODO &&
            strcmp(directorio[i].dir_nfich, nombre) == 0)
            return (int)directorio[i].dir_inodo;
    }
    return -1;
}

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos)
{
    for (int i = 0; i < MAX_FICHEROS; i++) {
        if (directorio[i].dir_inodo != NULL_INODO) {
            unsigned short ino = directorio[i].dir_inodo;
            unsigned int size = inodos->blq_inodos[ino].size_fichero;
            printf("%s\t%u\t%u\n", directorio[i].dir_nfich, ino, size);
        }
    }
}

int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombreantiguo, char *nombrenuevo)
{
    (void)inodos;
    int idx = -1;
    for (int i = 0; i < MAX_FICHEROS; i++) {
        if (directorio[i].dir_inodo != NULL_INODO &&
            strcmp(directorio[i].dir_nfich, nombreantiguo) == 0) {
            idx = i;
            break;
        }
    }
    if (idx < 0) {
        printf("Error: fichero %s no encontrado\n", nombreantiguo);
        return -1;
    }
    for (int i = 0; i < MAX_FICHEROS; i++) {
        if (directorio[i].dir_inodo != NULL_INODO &&
            strcmp(directorio[i].dir_nfich, nombrenuevo) == 0) {
            printf("Error: %s ya existe\n", nombrenuevo);
            return -1;
        }
    }
    strncpy(directorio[idx].dir_nfich, nombrenuevo, LEN_NFICH - 1);
    directorio[idx].dir_nfich[LEN_NFICH - 1] = '\0';
    return 0;
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
             EXT_DATOS *memdatos, char *nombre)
{
    int ino = BuscaFich(directorio, inodos, nombre);
    if (ino < 0) {
        printf("Error: fichero %s no encontrado\n", nombre);
        return -1;
    }
    EXT_SIMPLE_INODE *in = &inodos->blq_inodos[ino];
    unsigned int remaining = in->size_fichero;
    for (int b = 0; b < MAX_NUMS_BLOQUE_INODO && remaining > 0; b++) {
        if (in->i_nbloque[b] == NULL_BLOQUE) break;
        int abs_b = in->i_nbloque[b];
        int rel_b = abs_b - PRIM_BLOQUE_DATOS;
        unsigned int n = remaining > SIZE_BLOQUE ? SIZE_BLOQUE : remaining;
        fwrite(memdatos[rel_b].dato, 1, n, stdout);
        remaining -= n;
    }
    printf("\n");
    return 0;
}

int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre, FILE *fich)
{
    (void)fich;
    int idx = -1, ino = -1;
    for (int i = 0; i < MAX_FICHEROS; i++) {
        if (directorio[i].dir_inodo != NULL_INODO &&
            strcmp(directorio[i].dir_nfich, nombre) == 0) {
            idx = i;
            ino = directorio[i].dir_inodo;
            break;
        }
    }
    if (idx < 0) {
        printf("Error: fichero %s no encontrado\n", nombre);
        return -1;
    }

    EXT_SIMPLE_INODE *in = &inodos->blq_inodos[ino];

    for (int b = 0; b < MAX_NUMS_BLOQUE_INODO; b++) {
    if (in->i_nbloque[b] != NULL_BLOQUE) {
      int abs_b = in->i_nbloque[b];
      if (abs_b >= PRIM_BLOQUE_DATOS && abs_b < MAX_BLOQUES_PARTICION)
        ext_bytemaps->bmap_bloques[abs_b] = 0;
        ext_superblock->s_free_blocks_count++;
        in->i_nbloque[b] = NULL_BLOQUE;
      }
    }
    in->size_fichero = 0;

    ext_bytemaps->bmap_inodos[ino] = 0;
    ext_superblock->s_free_inodes_count++;

    directorio[idx].dir_inodo = NULL_INODO;
    directorio[idx].dir_nfich[0] = '\0';

    return 0;
}

int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino, FILE *fich)
{
    (void)fich;
    int ino_src = BuscaFich(directorio, inodos, nombreorigen);
    if (ino_src < 0) {
        printf("Error: origen %s no encontrado\n", nombreorigen);
        return -1;
    }
    if (BuscaFich(directorio, inodos, nombredestino) >= 0) {
        printf("Error: destino %s ya existe\n", nombredestino);
        return -1;
    }

    int dir_idx = -1;
    for (int i = 0; i < MAX_FICHEROS; i++) {
        if (directorio[i].dir_inodo == NULL_INODO) {
            dir_idx = i;
            break;
        }
    }
    if (dir_idx < 0) {
        printf("Error: directorio lleno\n");
        return -1;
    }

    int ino_dst = primer_inodo_libre(ext_bytemaps);
    if (ino_dst < 0) {
        printf("Error: no hay inodos libres\n");
        return -1;
    }

    EXT_SIMPLE_INODE *src = &inodos->blq_inodos[ino_src];
    EXT_SIMPLE_INODE *dst = &inodos->blq_inodos[ino_dst];

    dst->size_fichero = src->size_fichero;
    for (int b = 0; b < MAX_NUMS_BLOQUE_INODO; b++)
        dst->i_nbloque[b] = NULL_BLOQUE;

    unsigned int remaining = src->size_fichero;
    for (int b = 0; b < MAX_NUMS_BLOQUE_INODO && remaining > 0; b++) {
        if (src->i_nbloque[b] == NULL_BLOQUE) break;

        int new_abs = primer_bloque_libre(ext_bytemaps);
        if (new_abs < 0) {
            printf("Error: no hay bloques libres\n");
            for (int k = 0; k < b; k++) {
                ext_bytemaps->bmap_bloques[dst->i_nbloque[k]] = 0;
                ext_superblock->s_free_blocks_count++;
                dst->i_nbloque[k] = NULL_BLOQUE;
            }
            ext_bytemaps->bmap_inodos[ino_dst] = 0;
            ext_superblock->s_free_inodes_count++;
            return -1;
        }

        dst->i_nbloque[b] = (unsigned short)new_abs;
        ext_bytemaps->bmap_bloques[new_abs] = 1;
        ext_superblock->s_free_blocks_count--;

        unsigned int n = remaining > SIZE_BLOQUE ? SIZE_BLOQUE : remaining;
        int src_rel = src->i_nbloque[b] - PRIM_BLOQUE_DATOS;
        int dst_rel = new_abs - PRIM_BLOQUE_DATOS;
        memcpy(memdatos[dst_rel].dato, memdatos[src_rel].dato, n);
        remaining -= n;
    }

    ext_bytemaps->bmap_inodos[ino_dst] = 1;
    ext_superblock->s_free_inodes_count--;

    strncpy(directorio[dir_idx].dir_nfich, nombredestino, LEN_NFICH - 1);
    directorio[dir_idx].dir_nfich[LEN_NFICH - 1] = '\0';
    directorio[dir_idx].dir_inodo = (unsigned short)ino_dst;

    return 0;
}

void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich)
{
    fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET);
    fwrite(inodos, SIZE_BLOQUE, 1, fich);

    fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET);
    fwrite(directorio, sizeof(EXT_ENTRADA_DIR), MAX_FICHEROS, fich);
}

void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich)
{
    fseek(fich, 1 * SIZE_BLOQUE, SEEK_SET);
    fwrite(ext_bytemaps, SIZE_BLOQUE, 1, fich);
}

void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich)
{
    fseek(fich, 0, SEEK_SET);
    fwrite(ext_superblock, SIZE_BLOQUE, 1, fich);
}

void GrabarDatos(EXT_DATOS *memdatos, FILE *fich)
{
    fseek(fich, PRIM_BLOQUE_DATOS * SIZE_BLOQUE, SEEK_SET);
    fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich);
}

int main(void)
{
    char comando[LONGITUD_COMANDO];
    char orden[LONGITUD_COMANDO];
    char argumento1[LONGITUD_COMANDO];
    char argumento2[LONGITUD_COMANDO];

    EXT_SIMPLE_SUPERBLOCK ext_superblock;
    EXT_BYTE_MAPS ext_bytemaps;
    EXT_BLQ_INODOS ext_blq_inodos;
    EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
    EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
    EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
    int grabardatos = 0;
    FILE *fent;

    fent = fopen("particion_test.bin", "r+b");
    if (!fent) {
        perror("particion_test.bin");
        return 1;
    }

    fread(datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);

    memcpy(&ext_superblock, &datosfich[0], SIZE_BLOQUE);
    memcpy(&ext_bytemaps,   &datosfich[1], SIZE_BLOQUE);
    memcpy(&ext_blq_inodos, &datosfich[2], SIZE_BLOQUE);
    memcpy(directorio, &datosfich[3], sizeof(directorio));
    memcpy(memdatos,        &datosfich[4], MAX_BLOQUES_DATOS * SIZE_BLOQUE);

    for (;;) {
        do {
            printf(">> ");
            fflush(stdin);
            if (!fgets(comando, LONGITUD_COMANDO, stdin))
                return 0;
        } while (ComprobarComando(comando, orden, argumento1, argumento2) != 0);

        if (strcmp(orden, "dir") == 0) {
            Directorio(directorio, &ext_blq_inodos);
            continue;
        }
        if (strcmp(orden, "bytemaps") == 0) {
            Printbytemaps(&ext_bytemaps);
            continue;
        }
        if (strcmp(orden, "info") == 0) {
            LeeSuperBloque(&ext_superblock);
            continue;
        }
        if (strcmp(orden, "print") == 0) {
            Imprimir(directorio, &ext_blq_inodos, memdatos, argumento1);
            continue;
        }
        if (strcmp(orden, "rename") == 0) {
            Renombrar(directorio, &ext_blq_inodos, argumento1, argumento2);
        }
        else if (strcmp(orden, "remove") == 0) {
            Borrar(directorio, &ext_blq_inodos, &ext_bytemaps,
                   &ext_superblock, argumento1, fent);
        }
        else if (strcmp(orden, "copy") == 0) {
            Copiar(directorio, &ext_blq_inodos, &ext_bytemaps,
                   &ext_superblock, memdatos, argumento1, argumento2, fent);
            grabardatos = 1;
        }
        else if (strcmp(orden, "salir") == 0) {
            Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent);
            GrabarByteMaps(&ext_bytemaps, fent);
            GrabarSuperBloque(&ext_superblock, fent);
            GrabarDatos(memdatos, fent);
            fclose(fent);
            return 0;
        }

        Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent);
        GrabarByteMaps(&ext_bytemaps, fent);
        GrabarSuperBloque(&ext_superblock, fent);
        if (grabardatos) {
            GrabarDatos(memdatos, fent);
            grabardatos = 0;
        }
    }
}