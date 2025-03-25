#!/bin/bash

# Path to the JSON file
FILE1="/etc/networklayout.json"

# Check if the file exists
if [ ! -f "$FILE1" ]; then
  echo "$FILE1 does not exist."
  exit 1
fi

# Check if "cage_info" is present in FILE1
if ! grep -q '"cage_info"' "$FILE1"; then
  # Read the contents of the JSON file
  CONTENT1=$(cat "$FILE1")

  # Remove the closing bracket from the first JSON file
  CONTENT1=$(echo "$CONTENT1" | sed '$ s/.$//')

  # Add a comma if the file is not empty (i.e., it contains more than just the opening bracket)
  if [ $(wc -c <"$FILE1") -gt 2 ]; then
    CONTENT1="${CONTENT1},"
  fi
  # Define the cage_info content
  CAGE_INFO='
    "cage_info": [
        {
            "cageNumber": 1,
            "attachType": "SFP",
            "name": "eth1"   }
    ]
}'

  # Append the new data and close the JSON object
  echo "${CONTENT1}${CAGE_INFO}" > "$FILE1"

  echo "cage_info added successfully!"
else
  echo "cage_info already exists in $FILE1."
fi

