### Install the esp-idf GUI/CLI.

To quickly access the idf venv in the current shell add
```alias get_idf='source "$HOME/.espressif/tools/activate<version>.sh"'``` to the
```~/.bashrc```. Then open a new terminal and type get_idf whenever you need the toolchain.

### How to set up ESP-IDF project in CLion

https://www.jetbrains.com/help/clion/esp-idf.html
Note: instead of export.sh use activate_idf_*.sh as an environmental file which is stored in the first level
tools/directory (before esp-idf directory).
After setup using Tools → Cmake clean cache and reload the project.