#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <cstring>
#include <fstream>

using namespace std;

int main() {
    // Tamaños de matrices para las pruebas
    vector<int> sizes = {100, 1000, 10000};

    // resultados a un archivo
    ofstream results_file("performance_results.txt");
    if (!results_file.is_open()) {
        cerr << "Error al abrir el archivo performance_results.txt" << endl;
        return EXIT_FAILURE;
    }

    // header archivo
    results_file << "Matrix Size,Loop 1 (ns),Loop 2 (ns)" << endl;

    cout << "Iniciando pruebas de rendimiento..." << endl;

    for (int MAX : sizes) {
        cout << "Procesando matriz de tamaño: " << MAX << "x" << MAX << endl;

        // --- Asignación de Memoria ---
        double** A = new double*[MAX];
        if (MAX > 0) {
            A[0] = new double[MAX * MAX];
            for (int i = 1; i < MAX; i++) {
                A[i] = A[i-1] + MAX;
            }
            memset(A[0], 0.0, MAX * MAX * sizeof(double));
        }

        double* x = new double[MAX];
        double* y = new double[MAX];

        // --- Inicialización de Datos Aleatorios ---
        std::random_device rd;
        std::default_random_engine eng(rd());
        std::uniform_real_distribution<double> distr(0.0, 10.0);

        for (int i = 0; i < MAX; i++) {
            x[i] = distr(eng);
            y[i] = 0.0; // Inicializar y
        }

        for (int i = 0; i < MAX; i++) {
            for (int j = 0; j < MAX; j++) {
                A[i][j] = distr(eng);
            }
        }

        cout << "  Datos inicializados." << endl;

        // --- Primer Par de Bucles (Cache-Friendly) ---
        auto start = chrono::steady_clock::now();
        for (int i = 0; i < MAX; i++) {
            for (int j = 0; j < MAX; j++) {
                y[i] += A[i][j] * x[j];
            }
        }
        auto end = chrono::steady_clock::now();
        auto loop1_duration = chrono::duration_cast<chrono::nanoseconds>(end - start).count();
        
        cout << "  El primer bucle duró: " << loop1_duration << " ns" << endl;


        // Reiniciar y
        for (int i = 0; i < MAX; i++) {
            y[i] = 0.0;
        }

        // --- Segundo Par de Bucles (Cache-Unfriendly) ---
        start = chrono::steady_clock::now();
        for (int j = 0; j < MAX; j++) {
            for (int i = 0; i < MAX; i++) {
                y[i] += A[i][j] * x[j];
            }
        }
        end = chrono::steady_clock::now();
        auto loop2_duration = chrono::duration_cast<chrono::nanoseconds>(end - start).count();

        cout << "  El segundo bucle duró: " << loop2_duration << " ns" << endl;

        // Escribir resultados al archivo
        results_file << MAX << "," << loop1_duration << "," << loop2_duration << endl;

        // --- Liberar Memoria ---
        if (MAX > 0) {
            delete[] A[0];
        }
        delete[] A;
        delete[] x;
        delete[] y;
        
        cout << "------------------------------------" << endl;
    }

    results_file.close();
    cout << "Resultados guardados en performance_results.txt" << endl;

    return 0;
}