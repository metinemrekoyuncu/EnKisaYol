from console_ui import ConsoleUI
from graph import Graph
from time import perf_counter
ui=ConsoleUI(Graph.from_file('data/sehirler.csv'))
for x in range(3):
 a=perf_counter()
 hits=sum(ui.resolve_city('ISTANBUL')[0] is not None for i in range(10000))
 b=perf_counter()
 hits+=sum(bool(ui.resolve_city('Ankra')[1]) for i in range(500))
 c=perf_counter()
 print('Python',x+1,(b-a)*100,(c-b)*2000,hits,sep=',')
