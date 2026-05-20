using System;
using System.Collections;
using System.Linq;

public class PasswordValidator
{
    public PasswordValidator()
    {
    }
	public bool validatePassword(string pwd)
	{
        if (pwd == "" || pwd == null) return false;

        if (pwd.Length < 5 || pwd.Length > 16) return false;

        if(!pwd.Any(char.IsDigit)) return false;

        if (!pwd.Any(char.IsLower) || !pwd.Any(char.IsUpper)) return false;

        return true;
    }
}
