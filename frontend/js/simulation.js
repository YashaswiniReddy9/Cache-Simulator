(function () {
  let paused = false;
  let runTimer = null;

  function config() {
    return {
      l1Capacity: Number(document.getElementById("l1Capacity").value),
      l2Capacity: Number(document.getElementById("l2Capacity").value),
      l1Cost: Number(document.getElementById("l1Cost").value),
      l2Cost: Number(document.getElementById("l2Cost").value),
      memoryCost: Number(document.getElementById("memoryCost").value),
      mode: document.getElementById("cacheMode").value,
      policy: document.getElementById("policy").value
    };
  }

  async function start() {
    if (!CacheApp.currentTrace.length) {
      await generate(document.getElementById("traceType").value);
    }
    await CacheApp.api("/api/config", {
      method:"POST",
      headers:{"Content-Type":"application/json"},
      body:JSON.stringify(config())
    });
    await CacheApp.api("/api/simulation/start", {
      method:"POST",
      headers:{"Content-Type":"application/json"},
      body:JSON.stringify({...config(), trace:CacheApp.currentTrace})
    });
    paused = false;
    document.getElementById("operationBanner").textContent = "Simulation ready.";
    await refreshProgress();
    dashboardRefresh();
  }

  async function step() {
    const status = await CacheApp.api("/api/simulation/status");
    if (status.position >= status.traceSize) {
      CacheApp.toast("All requests completed");
      return;
    }
    const result = await CacheApp.api("/api/simulation/step", {method:"POST",headers:{"Content-Type":"application/json"},body:"{}"});
    const record = result.record;
    const banner = document.getElementById("operationBanner");
    banner.className = "operation-banner";
    if (record.cacheAction.includes("Promoted")) banner.classList.add("promote");
    else if (record.finalResult.includes("Miss")) banner.classList.add("miss");
    else banner.classList.add("hit");
    banner.textContent = `Request ${record.requestNumber}: ID ${record.id} (${record.operation}) - ${record.finalResult} | ${record.cacheAction} | Cost ${record.accessCost}`;
    await refreshProgress();
    await dashboardRefresh();
  }

  async function refreshProgress() {
    const status = await CacheApp.api("/api/simulation/status");
    document.getElementById("progressText").textContent = `${status.position} / ${status.traceSize} requests`;
    const percent = status.traceSize ? status.position / status.traceSize * 100 : 0;
    document.getElementById("progressBar").style.width = `${percent}%`;
  }

  function pause() {
    paused = true;
    if (runTimer) clearInterval(runTimer);
    CacheApp.toast("Simulation paused");
  }

  async function resume() {
    if (!paused) return;
    paused = false;
    CacheApp.toast("Simulation resumed");
    runAnimated();
  }

  async function runAnimated() {
    if (runTimer) clearInterval(runTimer);
    runTimer = setInterval(async () => {
      if (paused) return;
      const status = await CacheApp.api("/api/simulation/status");
      if (status.position >= status.traceSize) {
        clearInterval(runTimer);
        return;
      }
      await step();
    }, 90);
  }

  async function runAll() {
    if (!CacheApp.currentTrace.length) await start();
    paused = false;
    await CacheApp.api("/api/simulation/run", {method:"POST",headers:{"Content-Type":"application/json"},body:"{}"});
    await refreshProgress();
    await dashboardRefresh();
    CacheApp.toast("Simulation completed");
  }

  async function reset() {
    if (runTimer) clearInterval(runTimer);
    paused = false;
    await CacheApp.api("/api/simulation/reset", {method:"POST",headers:{"Content-Type":"application/json"},body:"{}"});
    await refreshProgress();
    await dashboardRefresh();
    document.getElementById("operationBanner").textContent = "Simulation reset.";
  }

  async function generate(type) {
    const count = Number(document.getElementById("traceCount").value);
    const uniqueItems = Number(document.getElementById("uniqueItems").value);
    const readPercent = Number(document.getElementById("readPercent").value);
    const seed = Number(document.getElementById("seed").value);
    const result = await CacheApp.api("/api/trace/generate", {
      method:"POST",
      headers:{"Content-Type":"application/json"},
      body:JSON.stringify({type,count,uniqueItems,readPercent,seed})
    });
    CacheApp.currentTrace = result.trace;
    await reset();
    CacheApp.toast(`${result.count} requests generated`);
  }

  document.getElementById("startSimulation").addEventListener("click", start);
  document.getElementById("stepButton").addEventListener("click", step);
  document.getElementById("pauseButton").addEventListener("click", pause);
  document.getElementById("resumeButton").addEventListener("click", resume);
  document.getElementById("runAllButton").addEventListener("click", runAll);
  document.getElementById("resetButton").addEventListener("click", reset);
  document.querySelectorAll(".generate").forEach(button => button.addEventListener("click", () => generate(button.dataset.type)));

  document.getElementById("csvUpload").addEventListener("change", async event => {
    const file = event.target.files[0];
    if (!file) return;
    const text = await file.text();
    const response = await fetch("/api/trace/upload", {method:"POST",headers:{"Content-Type":"text/csv"},body:text});
    const result = await response.json();
    CacheApp.currentTrace = text.split(/\r?\n/).slice(1).filter(line => line.trim()).map(line => {
      const parts = line.replace(/,/g," ").trim().split(/\s+/);
      return {id:Number(parts[0]), operation:parts[1] === "WRITE" ? "WRITE" : "READ"};
    });
    await reset();
    CacheApp.toast(`${result.count} CSV requests uploaded`);
  });

  document.getElementById("downloadTrace").addEventListener("click", () => {
    const rows = CacheApp.currentTrace.map(item => [item.id,item.operation]);
    CacheApp.downloadCsv("cache_trace.csv",["id","operation"],rows);
  });

  window.runSimulationStep = step;
})();
