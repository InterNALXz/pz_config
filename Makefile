TARGET_SO:=libpzconfig.so
TARGET_EXE:=tr

FILE_SO:=pz_config.c
CC:=gcc
#ADDRESS_SANTI:=-fsanitize=address

all: $(TARGET_SO) $(TARGET_EXE) 

$(TARGET_EXE): main.o
	$(CC) $^ $(ADDRESS_SANTI) -lpzconfig -g -o $@ 

$(TARGET_SO): $(FILE_SO).o
	$(CC) $(ADDRESS_SANTI) -shared -g -o $@ $^
	cp $@ /usr/local/lib/

$(FILE_SO).o: $(FILE_SO)
	$(CC) $(ADDRESS_SANTI) -c -fPIC $< -g -o $@

main.o: test_register.c
	$(CC) $(ADDRESS_SANTI) -c $< -g -o $@

clean:
	rm -f $(TARGET_EXE) $(TARGET_SO) *.o
