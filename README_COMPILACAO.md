# RPS VINTAGE COMP — Código-Fonte C++ (VST3 / VST2)

Este pacote contém o projeto completo em **C++17 + JUCE + CMake** com exatamente o mesmo motor DSP, parâmetros e disposição visual do protótipo **RPS VINTAGE COMP**.

## Opção 1 (Mais Fácil — Sem instalar nada no PC): Compilar na nuvem via GitHub Actions
O pacote já inclui o arquivo `.github/workflows/build-vst.yml`.
1. Crie uma conta gratuita no **GitHub** e crie um novo repositório.
2. Envie todos os arquivos extraídos (inclusive a pasta oculta `.github`) para o repositório.
3. Abra a aba **Actions** no GitHub, clique em **Build RPS VINTAGE COMP (Windows)** e em **Run workflow**.
4. Após ~4 minutos, baixe o arquivo **RPS-VINTAGE-COMP-Windows.zip** em *Artifacts* com o `.vst3` e `.exe` já compilados!

## Opção 2 (Visual Studio com interface gráfica via Projucer)
1. Baixe o **JUCE** em `juce.com/get-juce` e abra o **Projucer.exe**.
2. Crie um projeto **Plug-In -> Basic**, dê o nome **RPS VINTAGE COMP**.
3. Copie os 4 arquivos da pasta `Source/` para dentro da pasta `Source/` do projeto no Projucer.
4. Clique no ícone do **Visual Studio** no Projucer ("Save and Open in IDE") e pressione **Ctrl+Shift+B** (modo **Release x64**).

## Opção 3 (Via Terminal CMake no Windows)
Pré-requisitos: **Visual Studio 2022** (workload *Desenvolvimento para desktop com C++*), **CMake 3.22+** e **Git**.

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Arquivo gerado em:
`build/RpsVintageComp_artefacts/Release/VST3/RPS VINTAGE COMP.vst3`

### Opcional: compilar também em VST2 (.dll)
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DVST2_SDK_PATH="C:/Caminho/Para/VST2_SDK"
cmake --build build --config Release
```
