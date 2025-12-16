#!/bin/bash

LOG_FILE="/home/caio/AreaDeTrabalho/libsml/.gemini/tmp/memory_monitor.log"
MONITOR_INTERVAL=1 # seconds

echo "Starting memory monitoring..." > "$LOG_FILE"
echo "Timestamp,Python_PID,Python_RSS_KB,Libsml_PID,Libsml_RSS_KB" >> "$LOG_FILE"

# Start the benchmark in the background, redirecting stdout to capture libsml_bin PID
# Using a named pipe to avoid race conditions with background process output.
PIPE="/home/caio/AreaDeTrabalho/libsml/.gemini/tmp/libsml_pid_pipe_$$"
mkfifo "$PIPE"

# Run make from the root directory, passing stdout through a named pipe
# The make command's stdout is the stdout of the python script.
(cd /home/caio/AreaDeTrabalho/libsml && make bench-chembl-full > >(tee "$PIPE")) &
BENCHMARK_MAKE_PID=$! # This is the PID of the 'make' command
echo "Benchmark make process started with PID: $BENCHMARK_MAKE_PID" >> "$LOG_FILE"

# Wait for the Python script to print the libsml_bin PID to stdout
LIBSML_PID=""
while read line; do
  echo "DEBUG: Read from pipe: $line" >> "$LOG_FILE"
  if [[ "$line" =~ GEMINI_LIBSML_PID:\ ([0-9]+) ]]; then
    LIBSML_PID="${BASH_REMATCH[1]}"
    echo "libsml_bin PID identified: $LIBSML_PID" >> "$LOG_FILE"
    break
  fi
done < "$PIPE"

rm "$PIPE" # Clean up the named pipe

if [ -z "$LIBSML_PID" ]; then
  echo "Error: Could not determine libsml_bin PID. Exiting." >> "$LOG_FILE"
  # Clean up make process if PID not found
  kill -TERM "$BENCHMARK_MAKE_PID" > /dev/null 2>&1
  wait "$BENCHMARK_MAKE_PID" > /dev/null 2>&1
  exit 1
fi

# We need to find the actual Python PID which is the child of $BENCHMARK_MAKE_PID
PYTHON_BENCHMARK_PID=""
for i in $(seq 1 10); do # Try a few times in case Python hasn't started yet
    PYTHON_BENCHMARK_PID=$(pgrep -P "$BENCHMARK_MAKE_PID" python)
    if [ -n "$PYTHON_BENCHMARK_PID" ]; then
        echo "Python benchmark PID identified: $PYTHON_BENCHMARK_PID" >> "$LOG_FILE"
        break
    fi
    sleep 1
done

if [ -z "$PYTHON_BENCHMARK_PID" ]; then
    echo "Error: Could not determine Python benchmark PID. Exiting." >> "$LOG_FILE"
    kill -TERM "$BENCHMARK_MAKE_PID" > /dev/null 2>&1
    wait "$BENCHMARK_MAKE_PID" > /dev/null 2>&1
    exit 1
fi


while ps -p "$PYTHON_BENCHMARK_PID" > /dev/null || ps -p "$LIBSML_PID" > /dev/null; do
  TIMESTAMP=$(date +%s)

  # Get Python script's RSS
  PYTHON_RSS=$(ps -p "$PYTHON_BENCHMARK_PID" -o rss= 2>/dev/null | xargs)
  PYTHON_RSS_KB=${PYTHON_RSS:-0} # Default to 0 if process not found

  # Get libsml_bin's RSS
  LIBSML_RSS=$(ps -p "$LIBSML_PID" -o rss= 2>/dev/null | xargs)
  LIBSML_RSS_KB=${LIBSML_RSS:-0} # Default to 0 if process not found

  echo "$TIMESTAMP,$PYTHON_BENCHMARK_PID,$PYTHON_RSS_KB,$LIBSML_PID,$LIBSML_RSS_KB" >> "$LOG_FILE"
  sleep "$MONITOR_INTERVAL"
done

echo "Monitoring finished." >> "$LOG_FILE"
wait "$BENCHMARK_MAKE_PID" # Ensure the make process fully completes
echo "Benchmark finished." >> "$LOG_FILE"