import json,hashlib,re,sys
d=json.load(open(sys.argv[1]))
out=[]
def walk(content):
    for el in content:
        if 'paragraph' in el:
            p=el['paragraph'];t=''.join(e.get('textRun',{}).get('content','') for e in p.get('elements',[]))
            out.append(('- ' if 'bullet' in p else '')+t.rstrip('\n'))
        elif 'table' in el:
            for row in el['table']['tableRows']:
                cells=[]
                for c in row['tableCells']:
                    tmp=[''.join(e.get('textRun',{}).get('content','') for e in ce['paragraph'].get('elements',[])).strip() for ce in c['content'] if 'paragraph' in ce]
                    cells.append(' / '.join(x for x in tmp if x))
                out.append(' | '.join(cells))
for tab in d['content']['tabs']:
    out.append('### TAB: '+tab['tabProperties']['title'])
    walk(tab['documentTab']['body']['content'])
text='\n'.join(out); open(sys.argv[2],'w').write(text)
print(hashlib.sha256(re.sub(r'\s+',' ',text).strip().encode()).hexdigest()[:16])
