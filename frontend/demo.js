import createCASModule from "/frontend/cas_wasm.js";
import katex from "https://cdn.jsdelivr.net/npm/katex@0.19.1/dist/katex.mjs";

const cas = await createCASModule();
console.log(cas);
function main()
{
    const cannonizeBtn = document.getElementById("cannonicalize");
    const factorizeBtn = document.getElementById("factor");

    const exprInput = document.getElementById("expr");
    const mathLatexInput = document.getElementById("math_latex_input");
    const mathLatexOutput = document.getElementById("math_latex_output");
    const mathStringInput = document.getElementById("math_string_input");
    const mathStringOutput = document.getElementById("math_string_output");

    let latexSettings = {
            delimiter: cas.Delimiter.None,
            mode: cas.DisplayMode.Block,
            preferRootNotation: true,
            fracForDivision: true
        }


    cannonizeBtn.addEventListener("click", () => {
        if (!exprInput.value) return;

        const inLatex = cas.getRawParsed(exprInput.value, true, latexSettings);
        const inString = cas.getRawParsed(exprInput.value);        
        const outLatex = cas.canonicalize(exprInput.value,true,latexSettings);
        const outString = cas.canonicalize(exprInput.value);

        mathStringInput.innerText = inString;
        mathStringOutput.innerText = outString;

        katex.render(inLatex, mathLatexInput, {
            displayMode: true,     
            throwOnError: false 
        });
        katex.render(outLatex, mathLatexOutput, {
            displayMode: true,     
            throwOnError: false 
        });
    });

    factorizeBtn.addEventListener("click", () => {
        if (!exprInput.value) return;

        const inLatex = cas.getRawParsed(exprInput.value, true, latexSettings);
        const inString = cas.getRawParsed(exprInput.value);        
        const outLatex = cas.factor(exprInput.value,true,latexSettings);
        const outString = cas.factor(exprInput.value);

        mathStringInput.innerText = inString;
        mathStringOutput.innerText = outString;

        katex.render(inLatex, mathLatexInput, {
            displayMode: true,     
            throwOnError: false 
        });
        katex.render(outLatex, mathLatexOutput, {
            displayMode: true,     
            throwOnError: false 
        });
    });
}

if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", main);
} else {
    main();
}