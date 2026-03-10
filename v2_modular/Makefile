# Ten san pham cuoi cung
TARGET = upgradedShell

# Danh sach cac ten file
SRCS = main.c builtins.c parser.c autocomplete.c executor.c

# Bien dich
$(TARGET): $(SRCS)
	gcc $(SRCS) -o $(TARGET) -lreadline

# Compile and Run
run: $(TARGET)
	./$(TARGET)

# Cleanup
clean:
	rm -f $(TARGET)