#include <stdio.h>
#include <string.h>

#define NUM_ZONAS 5
#define DIAS_HISTORICOS 30
#define LIMITE_PM25 25.0
#define LIMITE_NO2 200.0

// Estructura principal
struct Zona {
    char nombre[50];
    float pm25[DIAS_HISTORICOS];
    float no2[DIAS_HISTORICOS];
    float temperatura;
    float promedioPM25;
    float promedioNO2;
    float prediccionPM25;
    float prediccionNO2;
    int nivelAlerta;
};

// Prototipos
void inicializar(struct Zona *zonas);
void cargarDatos(struct Zona *zonas);
void guardarDatos(struct Zona *zonas);
void calcularPromedios(struct Zona *zona);
void predecir(struct Zona *zona);
void evaluarAlertas(struct Zona *zona);
void mostrarEstado(struct Zona *zonas);
void mostrarPredicciones(struct Zona *zonas);
void mostrarAlertas(struct Zona *zonas);
void exportarReporte(struct Zona *zonas);

int main() {
    struct Zona zonas[NUM_ZONAS];
    int opcion;
    float temp;
    
    printf("===== SISTEMA DE CONTAMINACION DEL AIRE =====\n\n");
    
    inicializar(zonas);
    cargarDatos(zonas);
    
    do {
        printf("\n--- MENU ---\n");
        printf("1. Ingresar temperatura\n");
        printf("2. Calcular predicciones y alertas\n");
        printf("3. Ver estado actual\n");
        printf("4. Ver predicciones y alertas\n");
        printf("5. Exportar reporte\n");
        printf("6. Salir\n");
        printf("Opcion: ");
        scanf("%d", &opcion);
        
        switch (opcion) {
            case 1:
                printf("Temperatura (C): ");
                scanf("%f", &temp);
                for (int i = 0; i < NUM_ZONAS; i++) 
                    zonas[i].temperatura = temp;
                printf("Temperatura actualizada\n");
                break;
            case 2:
                for (int i = 0; i < NUM_ZONAS; i++) {
                    predecir(&zonas[i]);
                    evaluarAlertas(&zonas[i]);
                }
                printf("Predicciones calculadas\n");
                break;
            case 3:
                mostrarEstado(zonas);
                break;
            case 4:
                mostrarPredicciones(zonas);
                mostrarAlertas(zonas);
                break;
            case 5:
                exportarReporte(zonas);
                guardarDatos(zonas);
                break;
            case 6:
                guardarDatos(zonas);
                printf("Hasta pronto\n");
                break;
            default:
                printf("Opcion invalida\n");
        }
    } while (opcion != 6);
    
    return 0;
}

void inicializar(struct Zona *zonas) {
    char nombres[NUM_ZONAS][50] = {"Norte", "Sur", "Centro", "Este", "Oeste"};
    
    for (int i = 0; i < NUM_ZONAS; i++) {
        strcpy(zonas[i].nombre, nombres[i]);
        zonas[i].temperatura = 20.0;
        zonas[i].nivelAlerta = 0;
    }
}

void cargarDatos(struct Zona *zonas) {
    FILE *archivo = fopen("datos.txt", "r");
    
    if (archivo == NULL) {
        printf("Generando datos iniciales...\n");
        float basesPM25[5] = {20, 18, 26, 22, 19};
        float basesNO2[5] = {150, 140, 190, 160, 145};
        
        for (int i = 0; i < NUM_ZONAS; i++) {
            for (int j = 0; j < DIAS_HISTORICOS; j++) {
                zonas[i].pm25[j] = basesPM25[i] + (rand() % 11 - 5);
                zonas[i].no2[j] = basesNO2[i] + (rand() % 41 - 20);
            }
            calcularPromedios(&zonas[i]);
        }
        guardarDatos(zonas);
        return;
    }
    
    for (int i = 0; i < NUM_ZONAS; i++) {
        for (int j = 0; j < DIAS_HISTORICOS; j++) {
            fscanf(archivo, "%f %f", &zonas[i].pm25[j], &zonas[i].no2[j]);
        }
        calcularPromedios(&zonas[i]);
    }
    fclose(archivo);
    printf("Datos cargados\n");
}

void guardarDatos(struct Zona *zonas) {
    FILE *archivo = fopen("datos.txt", "w");
    
    if (archivo == NULL) return;
    
    for (int i = 0; i < NUM_ZONAS; i++) {
        for (int j = 0; j < DIAS_HISTORICOS; j++) {
            fprintf(archivo, "%.2f %.2f\n", zonas[i].pm25[j], zonas[i].no2[j]);
        }
    }
    fclose(archivo);
}

void calcularPromedios(struct Zona *zona) {
    float sumaPM25 = 0, sumaNO2 = 0;
    
    for (int i = 0; i < DIAS_HISTORICOS; i++) {
        sumaPM25 += zona->pm25[i];
        sumaNO2 += zona->no2[i];
    }
    
    zona->promedioPM25 = sumaPM25 / DIAS_HISTORICOS;
    zona->promedioNO2 = sumaNO2 / DIAS_HISTORICOS;
}

void predecir(struct Zona *zona) {
    float sumaPM25 = 0, sumaNO2 = 0, pesoTotal = 0;
    
    for (int i = 0; i < DIAS_HISTORICOS; i++) {
        float peso = (i < 3) ? 3.0 : (i < 7) ? 2.0 : 1.0;
        sumaPM25 += zona->pm25[DIAS_HISTORICOS - 1 - i] * peso;
        sumaNO2 += zona->no2[DIAS_HISTORICOS - 1 - i] * peso;
        pesoTotal += peso;
    }
    
    float factorTemp = 1.0 + (zona->temperatura - 20.0) * 0.02;
    if (factorTemp < 0.7) factorTemp = 0.7;
    if (factorTemp > 1.3) factorTemp = 1.3;
    
    zona->prediccionPM25 = (sumaPM25 / pesoTotal) * factorTemp;
    zona->prediccionNO2 = (sumaNO2 / pesoTotal) * factorTemp;
}

void evaluarAlertas(struct Zona *zona) {
    int alertaPM25 = (zona->prediccionPM25 > LIMITE_PM25);
    int alertaNO2 = (zona->prediccionNO2 > LIMITE_NO2);
    
    if (alertaPM25 && alertaNO2) 
        zona->nivelAlerta = 3;
    else if (alertaPM25 || alertaNO2) 
        zona->nivelAlerta = 2;
    else if (zona->prediccionPM25 > LIMITE_PM25 * 0.8 || zona->prediccionNO2 > LIMITE_NO2 * 0.8)
        zona->nivelAlerta = 1;
    else 
        zona->nivelAlerta = 0;
}

void mostrarEstado(struct Zona *zonas) {
    printf("\n=== ESTADO ACTUAL (Promedio 30 dias) ===\n");
    for (int i = 0; i < NUM_ZONAS; i++) {
        printf("\n%s:\n", zonas[i].nombre);
        printf("  PM2.5: %.2f (Limite: %.2f) %s\n", 
               zonas[i].promedioPM25, LIMITE_PM25,
               zonas[i].promedioPM25 > LIMITE_PM25 ? "[EXCEDE]" : "[OK]");
        printf("  NO2:   %.2f (Limite: %.2f) %s\n", 
               zonas[i].promedioNO2, LIMITE_NO2,
               zonas[i].promedioNO2 > LIMITE_NO2 ? "[EXCEDE]" : "[OK]");
    }
}

void mostrarPredicciones(struct Zona *zonas) {
    printf("\n=== PREDICCIONES (24 horas) ===\n");
    for (int i = 0; i < NUM_ZONAS; i++) {
        printf("\n%s:\n", zonas[i].nombre);
        printf("  PM2.5: %.2f\n", zonas[i].prediccionPM25);
        printf("  NO2:   %.2f\n", zonas[i].prediccionNO2);
    }
}

void mostrarAlertas(struct Zona *zonas) {
    printf("\n=== ALERTAS ===\n");
    int hayAlertas = 0;
    
    for (int i = 0; i < NUM_ZONAS; i++) {
        if (zonas[i].nivelAlerta > 0) {
            hayAlertas = 1;
            char *nivel = (zonas[i].nivelAlerta == 1) ? "AMARILLA" : 
                         (zonas[i].nivelAlerta == 2) ? "NARANJA" : "ROJA";
            char *recomendacion = (zonas[i].nivelAlerta == 1) ? "Reducir actividades fisicas" :
                                 (zonas[i].nivelAlerta == 2) ? "Restriccion vehicular" :
                                 "RESTRICCION ESTRICTA - CIERRE INDUSTRIAS";
            
            printf("\nALERTA %s - %s\n", nivel, zonas[i].nombre);
            printf("Recomendacion: %s\n", recomendacion);
        }
    }
    
    if (!hayAlertas) printf("\nNo hay alertas\n");
}

void exportarReporte(struct Zona *zonas) {
    FILE *archivo = fopen("reporte.txt", "w");
    if (archivo == NULL) return;
    
    fprintf(archivo, "=== REPORTE DE CONTAMINACION ===\n\n");
    
    fprintf(archivo, "ESTADO ACTUAL:\n");
    for (int i = 0; i < NUM_ZONAS; i++) {
        fprintf(archivo, "%s: PM2.5=%.2f NO2=%.2f\n", 
                zonas[i].nombre, zonas[i].promedioPM25, zonas[i].promedioNO2);
    }
    
    fprintf(archivo, "\nPREDICCIONES:\n");
    for (int i = 0; i < NUM_ZONAS; i++) {
        fprintf(archivo, "%s: PM2.5=%.2f NO2=%.2f\n", 
                zonas[i].nombre, zonas[i].prediccionPM25, zonas[i].prediccionNO2);
    }
    
    fprintf(archivo, "\nALERTAS:\n");
    for (int i = 0; i < NUM_ZONAS; i++) {
        if (zonas[i].nivelAlerta > 0) {
            char *nivel = (zonas[i].nivelAlerta == 1) ? "AMARILLA" : 
                         (zonas[i].nivelAlerta == 2) ? "NARANJA" : "ROJA";
            fprintf(archivo, "%s - %s\n", zonas[i].nombre, nivel);
        }
    }
    
    fclose(archivo);
    printf("Reporte exportado: reporte.txt\n");
}