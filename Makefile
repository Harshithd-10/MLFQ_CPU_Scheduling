
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Iinclude

TARGET = mlfq
API_TARGET = mlfq_api
TEST_TARGET = test_scheduler
AGING_TARGET = test_aging

CORE_SOURCES = src/process.c \
               src/queue.c \
               src/scheduler.c

SOURCES = src/main.c $(CORE_SOURCES)

TEST_SOURCES = tests/test_scheduler.c $(CORE_SOURCES)
AGING_SOURCES = tests/test_aging.c $(CORE_SOURCES)
API_SOURCES = src/api.c $(CORE_SOURCES)

all: $(TARGET) $(API_TARGET)

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

$(API_TARGET): $(API_SOURCES)
	$(CC) $(CFLAGS) $(API_SOURCES) -o $(API_TARGET)

$(TEST_TARGET): $(TEST_SOURCES)
	$(CC) $(CFLAGS) $(TEST_SOURCES) -o $(TEST_TARGET)

$(AGING_TARGET): $(AGING_SOURCES)
	$(CC) $(CFLAGS) $(AGING_SOURCES) -o $(AGING_TARGET)

test: $(TEST_TARGET) $(AGING_TARGET)
	./$(TEST_TARGET)
	./$(AGING_TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(API_TARGET) $(TEST_TARGET) $(AGING_TARGET) *.o

.PHONY: all test run clean
