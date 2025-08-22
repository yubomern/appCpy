import re
import tkinter as tk
from tkinter import filedialog, messagebox

def extract_words_and_values(xml_file):
    try:
        with open(xml_file, 'r', encoding='utf-8') as f:
            content = f.read()
        pattern = r'\b(etat_DEC_BPO_s\w*)="([^"]*)"'
        return re.findall(pattern, content)
    except Exception as e:
        messagebox.showerror("Erreur", str(e))
        return []

def choose_file_and_extract():
    file_path = filedialog.askopenfilename(filetypes=[("XML files", "*.xml")])
    if not file_path:
        return
    results = extract_words_and_values(file_path)
    for k, v in results:
        print(f"{k} = {v}")

root = tk.Tk()
btn = tk.Button(root, text="Charger XML", command=choose_file_and_extract)
btn.pack()
root.mainloop()
