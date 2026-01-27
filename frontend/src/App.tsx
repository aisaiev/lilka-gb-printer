import './App.css';

import { Tabs, TabsList, TabsTrigger, TabsContent } from '@/components/ui/tabs';
import { ReceiveImagesTab } from '@/components/ReceiveImagesTab';
import { PrintImagesTab } from '@/components/PrintImagesTab';
import { ImageIcon, PrinterIcon } from 'lucide-react';
import { SSEProvider } from '@/contexts/SSEContext';

function App() {
  return (
    <SSEProvider>
      <div className="flex flex-col h-full">
        <header className="mb-6">
          <h1 className="text-center text-4xl font-bold">
            Lilka Game Boy Printer
          </h1>
        </header>
        <main className="grow flex flex-col items-center p-6">
          <Tabs
            defaultValue="receive"
            className="w-full flex flex-col items-center flex-1"
          >
            <TabsList className="mb-6">
              <TabsTrigger value="receive" className="cursor-pointer">
                <ImageIcon />
                Receive Images
              </TabsTrigger>
              <TabsTrigger value="print" className="cursor-pointer">
                <PrinterIcon />
                Print Images
              </TabsTrigger>
            </TabsList>

            <TabsContent
              value="receive"
              className="w-full flex flex-col items-center justify-center"
            >
              <ReceiveImagesTab />
            </TabsContent>

            <TabsContent
              value="print"
              className="w-full flex flex-col items-center justify-center"
            >
              <PrintImagesTab />
            </TabsContent>
          </Tabs>
        </main>
      </div>
    </SSEProvider>
  );
}

export default App;
