#!/bin/bash

# Set the output executable name
EXECUTABLE="storage_engine"

# List of object files
OBJECT_FILES=(btree.o persistent.o loadfile.o storage_engine.o)

# Function to handle Ctrl + C (SIGINT)
cleanup_and_exit() {
    echo -e "\n⚠️  Script interrupted! Cleaning up..."
    cleanAll
    exit 1
}

# Trap SIGINT (Ctrl + C)
trap cleanup_and_exit SIGINT

# Function to check if libreadline-dev is installed
check_and_install_readline() {
    if dpkg -s libreadline-dev &>/dev/null; then
        echo "✅ libreadline-dev is already installed."
    else
        echo "⚠️ libreadline-dev not found. Installing..."
        sudo apt update && sudo apt install -y libreadline-dev
    fi
}

# Function to clean up old object and executable files
cleanAll() {
    echo "🧹 Cleaning up old object and executable files..."
    for file in "${OBJECT_FILES[@]}"; do
        [ -f "$file" ] && rm "$file" && echo "Deleted: $file"
    done
    [ -f "$EXECUTABLE" ] && rm "$EXECUTABLE" && echo "Deleted: $EXECUTABLE"
}

# Function to compile the source files
compile() {
    echo "🔧 Compiling source files..."
    g++ -c btree.cpp -o btree.o
    g++ -c persistent.cpp -o persistent.o
    g++ -c LoadFromFile.cpp -o loadfile.o
    g++ -c storage_engine.cpp -o storage_engine.o
}

# Function to link the object files
link() {
    echo "🔗 Linking object files..."
    g++ btree.o persistent.o loadfile.o storage_engine.o -o "$EXECUTABLE" -lreadline
}

# Function to run the executable
run() {
    echo "🚀 Running the program..."
    ./"$EXECUTABLE"
}

# Main script execution
check_and_install_readline  # Ensure readline is installed
cleanAll                    # Remove old files
compile && link             # Compile and link

if [ -f "$EXECUTABLE" ]; then
    run
else
    echo "❌ Build failed. Executable not created."
    exit 1
fi
