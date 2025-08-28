#include <iostream>
#include <vector>
#include <chrono>
#include <fstream>
#include <numeric> // Para std::accumulate

// --- Bloque para obtener información del sistema (Multiplataforma) ---
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

// Función para obtener el tamaño de página del sistema
long getPageSize() {
#ifdef _WIN32
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    return sysInfo.dwPageSize;
#else
    long pageSize = sysconf(_SC_PAGESIZE);
    if (pageSize < 0) {
        perror("sysconf a _SC_PAGESIZE falló");
        return 4096; // Un valor por defecto común
    }
    return pageSize;
#endif
}

// Función para obtener la memoria RAM física total
long long getTotalSystemMemory() {
#ifdef _WIN32
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    GlobalMemoryStatusEx(&status);
    return status.ullTotalPhys;
#else
    long pages = sysconf(_SC_PHYS_PAGES);
    long pageSize = sysconf(_SC_PAGESIZE);
    if (pages < 0 || pageSize < 0) {
        perror("sysconf para memoria física falló");
        return -1; // Indicar error
    }
    return (long long)pages * pageSize;
#endif
}
// --- Fin del bloque de información del sistema ---

int main() {
    // 1. Obtener características del sistema
    long pageSize = getPageSize();
    long long totalRam = getTotalSystemMemory();

    if (totalRam <= 0) {
        std::cerr << "No se pudo determinar la memoria RAM total. Saliendo." << std::endl;
        return 1;
    }

    // 2. Configurar el tamaño de la matriz para que sea grande
    // Usaremos ~1/4 de la RAM total para ser significativos pero seguros.
    long long arraySizeInBytes = totalRam / 4;
    int elementSize = sizeof(double);

    // Calculamos las dimensiones. Haremos que cada fila sea más grande que una página.
    int COLS = 2 * pageSize / elementSize;
    int ROWS = arraySizeInBytes / (COLS * elementSize);

    long long actualArraySize = (long long)ROWS * COLS * elementSize;

    std::cout << "--- Características del Sistema Detectadas ---" << std::endl;
    std::cout << "Tamaño de página: " << pageSize << " bytes" << std::endl;
    std::cout << "RAM Total: " << totalRam / (1024 * 1024) << " MB" << std::endl;
    std::cout << "-------------------------------------------" << std::endl;
    std::cout << "Configurando una matriz de " << ROWS << "x" << COLS 
              << " (" << actualArraySize / (1024 * 1024) << " MB)" << std::endl;
    std::cout << "ADVERTENCIA: El sistema puede volverse lento durante la prueba." << std::endl;
    
    // 3. Asignar e inicializar la matriz
    // Usamos un vector 1D para simular una matriz 2D y asegurar memoria contigua.
    std::vector<double> A( (long long)ROWS * COLS );
    std::cout << "Inicializando matriz (esto puede tardar)..." << std::endl;
    for(size_t i = 0; i < A.size(); ++i) {
        A[i] = i; // "Tocar" cada elemento para asegurar que la memoria sea asignada por el SO
    }
    std::cout << "Inicialización completa." << std::endl << std::endl;


    volatile double sum = 0.0; // volatile para evitar que el compilador optimice los bucles
    
    // 4. Prueba 1: Acceso Secuencial (Row-Major, amigable con la memoria virtual)
    std::cout << "Ejecutando Prueba 1: Acceso Secuencial (Cache/VM-Friendly)..." << std::endl;
    auto start_seq = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < ROWS; ++i) {
        for (int j = 0; j < COLS; ++j) {
            sum += A[(long long)i * COLS + j];
        }
    }

    auto end_seq = std::chrono::high_resolution_clock::now();
    auto duration_seq_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_seq - start_seq).count();
    std::cout << "Prueba 1 completada en: " << duration_seq_ms << " ms" << std::endl;


    sum = 0.0; // Reiniciar suma

    // 5. Prueba 2: Acceso por Columnas (Column-Major, hostil para la memoria virtual)
    std::cout << "\nEjecutando Prueba 2: Acceso por Columnas (Cache/VM-Unfriendly)..." << std::endl;
    std::cout << "Esta prueba puede ser MUY LENTA." << std::endl;
    auto start_col = std::chrono::high_resolution_clock::now();

    for (int j = 0; j < COLS; ++j) {
        for (int i = 0; i < ROWS; ++i) {
            sum += A[(long long)i * COLS + j];
        }
    }

    auto end_col = std::chrono::high_resolution_clock::now();
    auto duration_col_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_col - start_col).count();
    std::cout << "Prueba 2 completada en: " << duration_col_ms << " ms" << std::endl;

    // 6. Guardar resultados en archivo
    std::ofstream results_file("virtualMem_results.txt");
    if (results_file.is_open()) {
        results_file << "--- Resultados del Experimento de Memoria Virtual ---" << std::endl;
        results_file << "\n--- Configuración del Sistema ---" << std::endl;
        results_file << "Tamaño de Página: " << pageSize << " bytes" << std::endl;
        results_file << "Memoria RAM Total: " << totalRam / (1024 * 1024) << " MB" << std::endl;
        results_file << "Dimensiones de la Matriz: " << ROWS << "x" << COLS << std::endl;
        results_file << "Tamaño de la Matriz: " << actualArraySize / (1024 * 1024) << " MB" << std::endl;
        results_file << "\n--- Tiempos de Ejecución ---" << std::endl;
        results_file << "Acceso Secuencial (Fila-Mayor): " << duration_seq_ms << " ms" << std::endl;
        results_file << "Acceso por Columnas: " << duration_col_ms << " ms" << std::endl;
        
        results_file.close();
        std::cout << "\nResultados guardados en 'virtualMem_results.txt'." << std::endl;
    } else {
        std::cerr << "No se pudo abrir el archivo para guardar los resultados." << std::endl;
    }

    return 0;
}