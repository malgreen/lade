
config:
    cmake . -B build -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -G Ninja

build: config
    cmake --build build 

[unix]
run: build
    ./build/LADE

[windows]
run: build
    ./build/LADE.exe

clean:
    rm -rf build/

