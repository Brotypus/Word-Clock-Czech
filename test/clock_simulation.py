import tkinter as tk
import re

MATRIX_FILE = r"include\matrices.h"

hour = 0
minute = 0

MATRIX_SIZE = 8
CELL_SIZE = 70

letters = [
    "PJODSEDM",
    "SVEANACT",
    "YRIHPNUL",
    "ADEVACTY",
    "RICESATJ",
    "PSOESTED",
    "EMNUVLAE",
    "CTYRIMIN"
]

buffer = [[False for _ in range(MATRIX_SIZE)] for _ in range(MATRIX_SIZE)]

# -------------------------------------------------
# Matrix loader
# -------------------------------------------------

def remove_comments(text):
    text = re.sub(r"//.*", "", text)
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return text


def extract_array(text, array_name):

    pattern = (
        rf"{array_name}\s*"
        r"\[[^\]]*\]"
        r"(?:\[[^\]]*\])*"
        r"\s*=\s*(\{.*?\});"
    )

    match = re.search(pattern, text, re.S)

    if not match:
        raise Exception(f"{array_name} not found")

    data = match.group(1)

    data = data.replace("{", "[")
    data = data.replace("}", "]")

    return eval(data)

def load_matrices():

    with open(MATRIX_FILE, "r", encoding="utf8") as f:
        text = f.read()

    text = remove_comments(text)

    matrices = {}

    names = [
        "hour_matrices",
        "minute_tens_matrices",
        "minute_ones_matrices",
        "h_min_matrix",
        "sync_matrix",
        "error_matrix"
    ]

    for name in names:

        try:
            matrices[name] = extract_array(text, name)
            print("Loaded:", name)

        except:
            print("Missing:", name)

    return matrices


matrices = load_matrices()

hour_matrices = matrices["hour_matrices"]
minute_tens_matrices = matrices["minute_tens_matrices"]
minute_ones_matrices = matrices["minute_ones_matrices"]
h_min_matrix = matrices["h_min_matrix"]

# -------------------------------------------------
# GUI
# -------------------------------------------------

root = tk.Tk()
root.title("ESP32 Word Clock Simulator")
root.configure(bg="black")

pixels = []

for y in range(MATRIX_SIZE):

    row = []

    for x in range(MATRIX_SIZE):

        lbl = tk.Label(
            root,
            text=letters[y][x],
            bg="black",
            fg="#404040",
            font=("Arial", 42, "bold"),
            width=2,
            height=1
        )

        lbl.grid(
            row=y,
            column=x,
            sticky="nsew"
        )

        row.append(lbl)

    pixels.append(row)

time_label = tk.Label(
    root,
    text="00:00",
    font=("Arial", 22, "bold"),
    bg="black",
    fg="white"
)

time_label.grid(
    row=MATRIX_SIZE,
    column=0,
    columnspan=MATRIX_SIZE,
    sticky="ew"
)

# -------------------------------------------------
# FastLED simulation
# -------------------------------------------------

def clearBuffer():

    global buffer

    buffer = [
        [False for _ in range(MATRIX_SIZE)]
        for _ in range(MATRIX_SIZE)
    ]


def showBuffer():

    for y in range(MATRIX_SIZE):
        for x in range(MATRIX_SIZE):

            if buffer[y][x] == "red":

                pixels[y][x].config(
                    fg="red",
                    bg="black"
                )

            elif buffer[y][x] == "blue":

                pixels[y][x].config(
                    fg="white",
                    bg="black"
                )

            else:

                pixels[y][x].config(
                    fg="#404040",
                    bg="black"
                )


def drawMatrix(
        matrix,
        color,
        clearBufferFlag=True,
        showBufferFlag=True):

    if clearBufferFlag:
        clearBuffer()

    for y in range(MATRIX_SIZE):
        for x in range(MATRIX_SIZE):

            if matrix[y][x]:
                buffer[y][x] = color

    if showBufferFlag:
        showBuffer()


# -------------------------------------------------
# Clock logic
# -------------------------------------------------

def updateTime():

    global hour
    global minute

    displayHour = hour

    if displayHour > 12:
        displayHour -= 12

    tens = minute // 10
    ones = minute % 10

    drawMatrix(
        hour_matrices[displayHour],
        "blue",
        True,
        False
    )

    if 11 <= minute <= 19:

        drawMatrix(
            minute_ones_matrices[minute],
            "blue",
            False,
            False
        )

    else:

        drawMatrix(
            minute_tens_matrices[tens],
            "blue",
            False,
            False
        )

        if ones > 0 or (ones == 0 and tens == 0):

            drawMatrix(
                minute_ones_matrices[ones],
                "blue",
                False,
                False
            )

    drawMatrix(
        h_min_matrix,
        "red",
        False,
        True
    )

    time_label.config(
        text=f"{hour:02d}:{minute:02d}"
    )

# -------------------------------------------------
# Keyboard control
# -------------------------------------------------

def keyPressed(event):

    global hour
    global minute

    if event.keysym == "Right":

        minute += 1

        if minute > 59:
            minute = 0
            hour = (hour + 1) % 24

    elif event.keysym == "Left":

        minute -= 1

        if minute < 0:
            minute = 59
            hour = (hour - 1) % 24

    elif event.keysym == "Up":

        hour += 1

        if hour > 23:
            hour = 0

    elif event.keysym == "Down":

        hour -= 1

        if hour < 0:
            hour = 23

    updateTime()

# -------------------------------------------------

root.bind("<Key>", keyPressed)

updateTime()

root.mainloop()