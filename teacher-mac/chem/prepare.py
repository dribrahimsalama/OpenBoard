"""Prepare a private local copy of selected UK chemistry reference pages.

Run with PyMuPDF installed, passing a directory with the original board PDFs
named by specification code, and an output folder. Verify layout on revision.
"""
from pathlib import Path
import json,sys,fitz
inputs,output=map(Path,sys.argv[1:])
output.mkdir(parents=True,exist_ok=True)
boards=[
 ("7405","AQA","June 2023 insert",[(2,"Periodic table"),(3,"IR and NMR"),(4,"Biochemistry")]),
 ("H432","OCR A","Chemistry A",[(4,"Periodic table"),(2,"Constants and IR"),(3,"NMR")]),
 ("H433","OCR B","Salters",[(4,"Periodic table"),(1,"General data and genetic code"),(2,"DNA, organic reactions and IR"),(3,"NMR")]),
 ("9CH0","Edexcel","Pearson Edexcel",[(10,"Periodic table"),(5,"Physical constants"),(6,"Infrared spectroscopy"),(7,"NMR"),(8,"Electronegativity"),(9,"Electrode potentials")]),
 ("8462","AQA","Sample insert",[(1,"Periodic table")]),
 ("J248","OCR A","Gateway Science · June 2026",[(2,"Periodic table")]),
 ("J258","OCR B","Twenty First Century · June 2026",[(2,"Periodic table")]),
 ("1CH0","Edexcel","Specification · Appendix 3",[(59,"Periodic table")])]
urls=dict(s.split() for s in Path(__file__).with_name("urls").read_text().splitlines())
catalog=[]
for code,name,edition,pages in boards:
 d=fitz.open(inputs/(code+".pdf"))
 level="A level" if code in ("7405","H432","H433","9CH0") else "GCSE"
 entry=dict(code=code,board=name,edition=edition,level=level,url=urls[code],topics=[])
 for page,topic in pages:
  doc=fitz.open()
  doc.insert_pdf(d,from_page=page-1,to_page=page-1,links=False)
  if (code!="7405" and topic=="Periodic table") or (code in ["H432","H433"] and topic=="NMR") or (code=="H433" and page==2):
   doc[0].set_rotation(90)
  file=f"{name} {code} - {topic}.pdf"
  doc.save(output/file,garbage=4,deflate=True)
  entry["topics"].append(dict(title=topic,file=file,page=page))
 catalog.append(entry)
(output/"index.json").write_text(json.dumps(catalog,indent=2,ensure_ascii=False))
