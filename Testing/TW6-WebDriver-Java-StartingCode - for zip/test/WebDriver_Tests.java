

import org.junit.jupiter.api.BeforeEach;
import org.openqa.selenium.*;
import org.openqa.selenium.chrome.*;
import org.junit.jupiter.api.Test;
import org.openqa.selenium.support.ui.ExpectedCondition;
import org.openqa.selenium.support.ui.ExpectedConditions;
import org.openqa.selenium.support.ui.WebDriverWait;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.StandardCopyOption;
import java.time.Duration;

import static org.junit.jupiter.api.Assertions.*;

public class WebDriver_Tests {

    public WebDriver driver;

    @BeforeEach
    public void setup() {
        ChromeOptions options = new ChromeOptions();
        options.addArguments("--headless");

        this.driver = new ChromeDriver(options); // downloads chromedriver.exe to match your browser automatically
    }



    @Test
    public void testWebSearch() throws InterruptedException {
		
    driver.get("http://www.duckduckgo.com/");
    Thread.sleep(2000);  // wait 2 seconds, Let the user actually see something!
                               // Do NOT use Thread.sleep() in real tests.

    WebElement searchBox = driver.findElement(By.name("q"));
    searchBox.sendKeys("ChromeDriver");
    Thread.sleep(3000); // wait 3 seconds, Let the user actually see something!
    searchBox.submit();

    Thread.sleep(5000); // wait 5 seconds, Let the user actually see something!
    driver.quit();
    }

    @Test
    public void testAmazonLogin() throws InterruptedException, IOException {

        driver.get("http://www.amazon.com/");

        WebDriverWait wait = new WebDriverWait(driver, Duration.ofSeconds(10));
        WebElement element = wait.until(ExpectedConditions.visibilityOfElementLocated(By.id("nav-link-accountList-nav-line-1")));

        TakeScreenshot(driver,"search");

        String signInText = element.getText();
        assert(signInText.equals("Hello, sign in"));
        driver.quit();
    }

    @Test
    public void testSearchAndAddToCart() throws InterruptedException, IOException {

        driver.get("http://www.amazon.com/");

        WebDriverWait wait = new WebDriverWait(driver, Duration.ofSeconds(10));
        WebElement searchBox = wait.until(ExpectedConditions.visibilityOfElementLocated(By.id("twotabsearchtextbox")));

        TakeScreenshot(driver,"signin");

        searchBox.sendKeys("software testing");
        searchBox.submit();
        //wait

        WebElement addToCart = wait.until(ExpectedConditions.visibilityOfElementLocated(By.id("a-autoid-2-announce")));
        addToCart.click();
        //wait

        wait.until(ExpectedConditions.textToBePresentInElementLocated(By.id("nav-cart-count"),"1"));
        WebElement cart = driver.findElement(By.id("nav-cart-count"));
        String cartText = cart.getText();

        assert(cartText.contains("1"));
        driver.quit();
    }



    private String TakeScreenshot(WebDriver driver, String screenshotIdentifier ) throws IOException {
        String screenshotRootPath = "C:\\repo\\Classwork\\Testing\\TW6-WebDriver-Java-StartingCode - for zip\\";
        if (screenshotIdentifier.isEmpty())
            screenshotIdentifier = "___";
        //Convert web driver object to TakeScreenshot
        TakesScreenshot scrShot =((TakesScreenshot)driver);
        //Call getScreenshotAs method to create image file
        File srcFile=scrShot.getScreenshotAs(OutputType.FILE);
        //Build destination file path, with filename, extension  // Move image file to new destination
        String destFileWithPath = screenshotRootPath + screenshotIdentifier + "_screenshot.png";
        //Copy file to final destination
        String srcFileFromFile = String.valueOf(srcFile.toPath());
        Path srcPath = srcFile.toPath();
        Path destPath = Paths.get(destFileWithPath);
        Files.copy(srcPath, destPath, StandardCopyOption.REPLACE_EXISTING);

        return destFileWithPath;
    }

}
