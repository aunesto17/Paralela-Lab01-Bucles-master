#include <iostream>
#include <vector>
#include <chrono>
#include <fstream>
#include <numeric>   // Para std::iota
#include <algorithm> // Para std::random_shuffle
#include <random>

int main() {
    // Configurar un tamaño de datos grande para que la prueba sea significativa
    const int DATA_SIZE = 50000000;

    std::cout << "Configurando los datos de prueba (" << DATA_SIZE << " elementos)..." << std::endl;

    // --- Preparación de datos ---
    std::vector<double> vector_a(DATA_SIZE);
    std::vector<double> vector_b(DATA_SIZE);
    // Vector de índices para la prueba con dependencias
    std::vector<int> dependency_chain(DATA_SIZE);

    // Llenar el vector A con valores simples
    for (int i = 0; i < DATA_SIZE; ++i) {
        vector_a[i] = static_cast<double>(i);
    }

    // Crear una cadena de dependencias aleatoria (permutación)
    // p[i] contendrá un índice aleatorio a otro elemento.
    std::iota(dependency_chain.begin(), dependency_chain.end(), 0); // Llena con 0, 1, 2, ...
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(dependency_chain.begin(), dependency_chain.end(), g); // Mezcla los índices
    
    std::cout << "Datos listos. Iniciando pruebas." << std::endl << std::endl;

    // --- Prueba 1: Bucle con operaciones independientes (Amigable con ILP) ---
    std::cout << "Ejecutando Prueba 1: Operaciones Independientes (ILP-Friendly)..." << std::endl;
    auto start_friendly = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < DATA_SIZE; ++i) {
        // Cada cálculo es independiente del anterior.
        // El CPU puede procesar múltiples iteraciones en paralelo (pipeline/multiple issue).
        vector_b[i] = vector_a[i] * 1.5 + 7.0;
    }

    auto end_friendly = std::chrono::high_resolution_clock::now();
    auto duration_friendly_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_friendly - start_friendly).count();
    std::cout << "Prueba 1 completada en: " << duration_friendly_ms << " ms" << std::endl;

    // --- Prueba 2: Bucle con cadena de dependencias (Hostil para ILP) ---
    std::cout << "\nEjecutando Prueba 2: Cadena de Dependencias (ILP-Unfriendly)..." << std::endl;
    auto start_unfriendly = std::chrono::high_resolution_clock::now();
    
    // Usamos 'volatile' para asegurarnos de que el compilador no optimice demasiado el bucle.
    volatile int k = 0; 
    for (int i = 0; i < DATA_SIZE; ++i) {
        // El siguiente valor de 'k' depende del resultado de la lectura de memoria actual.
        // El CPU no puede iniciar la siguiente lectura hasta que la actual termine.
        // Esto provoca una parada del pipeline (pipeline stall) en cada iteración.
        k = dependency_chain[k];
    }

    auto end_unfriendly = std::chrono::high_resolution_clock::now();
    auto duration_unfriendly_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_unfriendly - start_unfriendly).count();
    std::cout << "Prueba 2 completada en: " << duration_unfriendly_ms << " ms" << std::endl;

    // --- Guardar resultados en archivo ---
    std::ofstream results_file("ilp_results.txt");
    if (results_file.is_open()) {
        results_file << "--- Resultados del Experimento de ILP ---" << std::endl;
        results_file << "Número de operaciones: " << DATA_SIZE << std::endl;
        results_file << "Tiempo del bucle con operaciones independientes (ILP-Friendly): " << duration_friendly_ms << " ms" << std::endl;
        results_file << "Tiempo del bucle con cadena de dependencias (ILP-Unfriendly): " << duration_unfriendly_ms << " ms" << std::endl;
        results_file.close();
        std::cout << "\nResultados guardados en 'ilp_results.txt'." << std::endl;
    } else {
        std::cerr << "No se pudo abrir el archivo para guardar los resultados." << std::endl;
    }

    return 0;
}