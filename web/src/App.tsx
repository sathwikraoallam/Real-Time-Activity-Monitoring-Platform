import { useState } from "react";
import Dashboard from "./pages/Dashboard";
import { ThemeProvider } from "./hooks/useTheme";

export default function App() {
  const [replayMode, setReplayMode] = useState(false);

  return (
    <ThemeProvider>
      <Dashboard replayMode={replayMode} onToggleReplay={() => setReplayMode((r) => !r)} />
    </ThemeProvider>
  );
}
